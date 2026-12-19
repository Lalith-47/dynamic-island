#include "wisprflowmonitor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

namespace {

constexpr int kProcPollMs = 3000;
constexpr int kKeyPollMs = 100;
constexpr int kMicPollMs = 450;
constexpr int kGraceTimeoutMs = 1400;

QVector<int> parseChord(const QString &spec)
{
    QVector<int> out;
    const int colon = spec.indexOf(QLatin1Char(':'));
    const QString raw = (colon >= 0) ? spec.mid(colon + 1) : spec;
    const QStringList parts = raw.split(QLatin1Char('+'), Qt::SkipEmptyParts);
    for (const QString &p : parts) {
        bool ok = false;
        const int vk = p.trimmed().toInt(&ok);
        if (ok && vk > 0) {
            out.append(vk);
        }
    }
    return out;
}

QString vkName(int vk)
{
    switch (vk) {
    case 160:
    case 161:
    case 16:
        return QStringLiteral("Shift");
    case 162:
    case 163:
    case 17:
        return QStringLiteral("Ctrl");
    case 164:
    case 165:
    case 18:
        return QStringLiteral("Alt");
    case 91:
    case 92:
        return QStringLiteral("Super");
    case 32:
        return QStringLiteral("Space");
    case 27:
        return QStringLiteral("Esc");
    default:
        if (vk >= 65 && vk <= 90) {
            return QString(QChar(vk));
        }
        return QString::number(vk);
    }
}

bool isMonitorSource(const QJsonObject &obj, const QJsonObject &props)
{
    const QString sourceName = obj.value(QStringLiteral("source_name")).toString();
    if (sourceName.endsWith(QLatin1String(".monitor"), Qt::CaseInsensitive)
        || sourceName.contains(QLatin1String("monitor"), Qt::CaseInsensitive)) {
        return true;
    }
    const QString targetObj = props.value(QStringLiteral("target.object")).toString();
    if (targetObj.endsWith(QLatin1String(".monitor"), Qt::CaseInsensitive)
        || targetObj.contains(QLatin1String("monitor"), Qt::CaseInsensitive)) {
        return true;
    }
    return false;
}

bool isWisprAudioStream(const QJsonObject &props)
{
    const QString appName = props.value(QStringLiteral("application.name")).toString().toLower();
    const QString binary = props.value(QStringLiteral("application.process.binary")).toString().toLower();
    const QString mediaName = props.value(QStringLiteral("media.name")).toString().toLower();
    return appName.contains(QLatin1String("wispr"))
        || binary.contains(QLatin1String("wispr"))
        || mediaName.contains(QLatin1String("wispr"))
        || (binary.contains(QLatin1String("chromium")) && appName.contains(QLatin1String("flow")));
}

} // namespace

WisprFlowMonitor::WisprFlowMonitor(QObject *parent)
    : QObject(parent)
{
    m_configDir = QDir::homePath() + QStringLiteral("/.config/Wispr Flow");
    m_approvedPath = m_configDir + QStringLiteral("/linux-helper-approved-shortcuts");
    m_keysDownPath = m_configDir + QStringLiteral("/linux-helper-keys-down");

    resolveLogo();
    loadShortcuts();

    m_procTimer.setInterval(kProcPollMs);
    m_procTimer.setTimerType(Qt::CoarseTimer);
    connect(&m_procTimer, &QTimer::timeout, this, &WisprFlowMonitor::checkProcess);

    m_keyTimer.setInterval(kKeyPollMs);
    connect(&m_keyTimer, &QTimer::timeout, this, &WisprFlowMonitor::checkKeysDown);

    m_micTimer.setInterval(kMicPollMs);
    connect(&m_micTimer, &QTimer::timeout, this, &WisprFlowMonitor::startMicQuery);

    m_graceTimer.setSingleShot(true);
    m_graceTimer.setInterval(kGraceTimeoutMs);
    connect(&m_graceTimer, &QTimer::timeout, this, [this]() {
        if (!m_micCapturing && !m_prevChordDown) {
            m_shortcutActive = false;
            recomputeListening();
        }
    });

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        if (path == m_keysDownPath) {
            checkKeysDown();
        } else if (path == m_approvedPath) {
            loadShortcuts();
        }
        ensureKeysWatcher();
    });

    connect(&m_pactlProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &WisprFlowMonitor::handlePactlFinished);
    connect(&m_pactlProcess, &QProcess::errorOccurred,
            this, &WisprFlowMonitor::handlePactlError);

    updateTimers();
}

WisprFlowMonitor::~WisprFlowMonitor()
{
    m_procTimer.stop();
    m_keyTimer.stop();
    m_micTimer.stop();
    m_graceTimer.stop();
    if (m_pactlProcess.state() != QProcess::NotRunning) {
        m_pactlProcess.kill();
        m_pactlProcess.waitForFinished(250);
    }
}

void WisprFlowMonitor::resolveLogo()
{
    const QString home = QDir::homePath();
    const QStringList candidates = {
        home + QStringLiteral("/.local/share/icons/hicolor/512x512/apps/wispr-flow.png"),
        home + QStringLiteral("/.local/share/icons/hicolor/256x256/apps/wispr-flow.png"),
        QStringLiteral("/usr/share/pixmaps/wispr-flow.png"),
        QStringLiteral("/usr/share/icons/hicolor/512x512/apps/wispr-flow.png"),
    };
    for (const QString &path : candidates) {
        if (QFileInfo::exists(path)) {
            m_logoUrl = QStringLiteral("file://") + path;
            return;
        }
    }
}

void WisprFlowMonitor::loadShortcuts()
{
    QVector<QVector<int>> chords;
    QVector<int> dismiss;
    QString label = QStringLiteral("Ctrl+Space");

    QFile f(m_approvedPath);
    if (f.open(QIODevice::ReadOnly)) {
        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            const QJsonObject obj = doc.object();
            const QJsonArray always = obj.value(QStringLiteral("always")).toArray();
            for (const QJsonValue &v : always) {
                const QString spec = v.toString();
                if (spec.startsWith(QLatin1String("ptt:")) || spec.startsWith(QLatin1String("popo:"))) {
                    const QVector<int> chord = parseChord(spec);
                    if (!chord.isEmpty()) {
                        chords.append(chord);
                        if (spec.startsWith(QLatin1String("ptt:"))) {
                            label = formatChord(chord);
                        }
                    }
                }
            }
            const QJsonArray dict = obj.value(QStringLiteral("dictation")).toArray();
            for (const QJsonValue &v : dict) {
                const QString spec = v.toString();
                if (spec.startsWith(QLatin1String("dismiss:"))) {
                    dismiss.append(parseChord(spec));
                }
            }
        }
    }

    if (chords.isEmpty()) {
        // Default fallback: LCtrl+Space
        chords.append({162, 32});
    }
    if (dismiss.isEmpty()) {
        dismiss.append(27);
    }

    m_triggerChords = chords;
    m_dismissKeys = dismiss;
    if (m_shortcutLabel != label) {
        m_shortcutLabel = label;
        Q_EMIT stateChanged();
    }
}

QString WisprFlowMonitor::formatChord(const QVector<int> &chord) const
{
    QStringList parts;
    for (int vk : chord) {
        parts.append(vkName(vk));
    }
    return parts.join(QLatin1Char('+'));
}

void WisprFlowMonitor::ensureKeysWatcher()
{
    const QStringList watched = m_watcher.files();
    if (QFileInfo::exists(m_keysDownPath) && !watched.contains(m_keysDownPath)) {
        m_watcher.addPath(m_keysDownPath);
    }
    if (QFileInfo::exists(m_approvedPath) && !watched.contains(m_approvedPath)) {
        m_watcher.addPath(m_approvedPath);
    }
}

void WisprFlowMonitor::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    Q_EMIT enabledChanged();
    updateTimers();
}

void WisprFlowMonitor::setSuspended(bool suspended)
{
    if (m_suspended == suspended) {
        return;
    }
    m_suspended = suspended;
    Q_EMIT suspendedChanged();
    updateTimers();
}

void WisprFlowMonitor::simulateListening(bool active)
{
    if (m_simulated == active) {
        return;
    }
    m_simulated = active;
    recomputeListening();
}

void WisprFlowMonitor::updateTimers()
{
    if (m_enabled && !m_suspended) {
        if (!m_procTimer.isActive()) {
            checkProcess();
            m_procTimer.start();
        }
        ensureKeysWatcher();
        if (m_running) {
            if (!m_keyTimer.isActive()) {
                m_keyTimer.start();
            }
            if (!m_micTimer.isActive()) {
                m_micTimer.start();
            }
        } else {
            m_keyTimer.stop();
            m_micTimer.stop();
            m_graceTimer.stop();
            m_shortcutActive = false;
            m_micCapturing = false;
            recomputeListening();
        }
    } else {
        m_procTimer.stop();
        m_keyTimer.stop();
        m_micTimer.stop();
        m_graceTimer.stop();
        m_shortcutActive = false;
        m_micCapturing = false;
        recomputeListening();
    }
}

void WisprFlowMonitor::checkProcess()
{
    bool found = false;
    QDir procDir(QStringLiteral("/proc"));
    const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool ok = false;
        const int pid = entry.toInt(&ok);
        if (!ok || pid <= 0) {
            continue;
        }
        QFile commFile(QStringLiteral("/proc/%1/comm").arg(pid));
        if (!commFile.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QString comm = QString::fromUtf8(commFile.readAll()).trimmed().toLower();
        if (comm.contains(QLatin1String("wispr"))) {
            found = true;
            break;
        }
    }

    if (m_running != found) {
        m_running = found;
        Q_EMIT stateChanged();
        updateTimers();
    }
}

bool WisprFlowMonitor::matchesChord(const QSet<int> &keysDown, const QVector<int> &chord) const
{
    if (chord.isEmpty()) {
        return false;
    }
    for (int req : chord) {
        // Treat left/right modifiers equivalently (LCtrl 162 / RCtrl 163 / Ctrl 17, etc.)
        bool matched = keysDown.contains(req);
        if (!matched && (req == 162 || req == 163 || req == 17)) {
            matched = keysDown.contains(162) || keysDown.contains(163) || keysDown.contains(17);
        } else if (!matched && (req == 160 || req == 161 || req == 16)) {
            matched = keysDown.contains(160) || keysDown.contains(161) || keysDown.contains(16);
        } else if (!matched && (req == 164 || req == 165 || req == 18)) {
            matched = keysDown.contains(164) || keysDown.contains(165) || keysDown.contains(18);
        }
        if (!matched) {
            return false;
        }
    }
    return true;
}

void WisprFlowMonitor::checkKeysDown()
{
    if (!m_running || !m_enabled || m_suspended) {
        return;
    }

    QFileInfo info(m_keysDownPath);
    if (!info.exists()) {
        // File removed while Wispr Flow is running -> treat all keys as released.
        if (m_prevChordDown) {
            m_prevChordDown = false;
            if (!m_micCapturing) {
                m_shortcutActive = false;
                m_graceTimer.stop();
                recomputeListening();
            }
        }
        return;
    }
    const qint64 mtimeMs = info.lastModified().toMSecsSinceEpoch();
    const bool isInitialRead = (m_lastKeysMtimeMs == 0);
    // Skip re-parsing when file hasn't changed and we've already processed it
    if (mtimeMs == m_lastKeysMtimeMs && !isInitialRead) {
        return;
    }
    m_lastKeysMtimeMs = mtimeMs;

    QFile f(m_keysDownPath);
    if (!f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QByteArray raw = f.readAll().trimmed();

    QSet<int> keysDown;
    if (!raw.isEmpty()) {
        const QJsonDocument doc = QJsonDocument::fromJson(raw);
        if (doc.isArray()) {
            const QJsonArray arr = doc.array();
            for (const QJsonValue &v : arr) {
                keysDown.insert(v.toInt());
            }
        }
    }
    // Note: if the file is empty (Wispr Flow truncates it on key release) or invalid,
    // keysDown is intentionally treated as empty so m_prevChordDown clears cleanly.

    // Ignore stale keys-down file left over before Dynamic Island started
    if (isInitialRead) {
        m_prevChordDown = false;
        return;
    }

    // Dismiss key (Esc) immediately closes the listening overlay
    for (int d : m_dismissKeys) {
        if (keysDown.contains(d)) {
            m_shortcutActive = false;
            m_prevChordDown = false;
            m_graceTimer.stop();
            recomputeListening();
            return;
        }
    }

    bool chordDown = false;
    for (const QVector<int> &chord : m_triggerChords) {
        if (matchesChord(keysDown, chord)) {
            chordDown = true;
            break;
        }
    }

    if (chordDown && !m_prevChordDown) {
        // Trigger edge! Expand immediately and start polling mic capture.
        m_shortcutActive = true;
        m_graceTimer.start();
        startMicQuery();
        recomputeListening();
    } else if (!chordDown && m_prevChordDown) {
        // Released: if PipeWire isn't actively capturing, collapse cleanly.
        if (!m_micCapturing) {
            m_graceTimer.start();
        }
    }
    m_prevChordDown = chordDown;
}

void WisprFlowMonitor::startMicQuery()
{
    if (!m_running || !m_enabled || m_suspended) {
        return;
    }
    if (m_pactlProcess.state() != QProcess::NotRunning) {
        return;
    }
    m_pactlProcess.start(QStringLiteral("pactl"),
                         {QStringLiteral("-f"), QStringLiteral("json"),
                          QStringLiteral("list"), QStringLiteral("source-outputs")});
}

void WisprFlowMonitor::handlePactlFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (!m_enabled || !m_running) {
        return;
    }

    bool capturing = false;
    if (exitStatus == QProcess::NormalExit && exitCode == 0) {
        const QJsonDocument doc = QJsonDocument::fromJson(m_pactlProcess.readAllStandardOutput());
        if (doc.isArray()) {
            const QJsonArray arr = doc.array();
            for (const QJsonValue &val : arr) {
                if (!val.isObject()) {
                    continue;
                }
                const QJsonObject obj = val.toObject();
                if (obj.value(QStringLiteral("corked")).toBool(false)) {
                    continue;
                }
                const QJsonObject props = obj.value(QStringLiteral("properties")).toObject();
                if (isMonitorSource(obj, props)) {
                    continue;
                }
                if (isWisprAudioStream(props)) {
                    capturing = true;
                    break;
                }
            }
        }
    }

    if (m_micCapturing != capturing) {
        const bool wasCapturing = m_micCapturing;
        m_micCapturing = capturing;
        if (capturing) {
            m_graceTimer.stop();
        } else if (wasCapturing || !m_prevChordDown) {
            // Mic session just ended -> immediately close the Wispr Flow card.
            m_shortcutActive = false;
            m_prevChordDown = false;
            m_graceTimer.stop();
        }
        recomputeListening();
    }
}

void WisprFlowMonitor::handlePactlError(QProcess::ProcessError)
{
    if (m_micCapturing) {
        m_micCapturing = false;
        recomputeListening();
    }
}

void WisprFlowMonitor::recomputeListening()
{
    const bool nowListening = m_simulated || m_shortcutActive || m_micCapturing;
    if (m_listening != nowListening) {
        m_listening = nowListening;
        Q_EMIT stateChanged();
    } else if (m_micCapturing || m_shortcutActive) {
        Q_EMIT stateChanged();
    }
}
