#include "privacymonitor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QtGlobal>

#include <unistd.h>

namespace {
constexpr int kPollIntervalMs = 3000;

bool isNumericName(const QString &name)
{
    if (name.isEmpty()) {
        return false;
    }
    for (const QChar ch : name) {
        if (!ch.isDigit()) {
            return false;
        }
    }
    return true;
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

    const QString nodeTarget = props.value(QStringLiteral("node.target")).toString();
    if (nodeTarget.endsWith(QLatin1String(".monitor"), Qt::CaseInsensitive)
        || nodeTarget.contains(QLatin1String("monitor"), Qt::CaseInsensitive)) {
        return true;
    }

    return false;
}
} // namespace

PrivacyMonitor::PrivacyMonitor(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(kPollIntervalMs);
    m_timer.setTimerType(Qt::CoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, &PrivacyMonitor::pollNow);

    connect(&m_pactlProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &PrivacyMonitor::handlePactlFinished);
    connect(&m_pactlProcess, &QProcess::errorOccurred,
            this, &PrivacyMonitor::handlePactlError);

    updateTimerState();
}

PrivacyMonitor::~PrivacyMonitor()
{
    m_timer.stop();
    if (m_pactlProcess.state() != QProcess::NotRunning) {
        m_pactlProcess.kill();
        m_pactlProcess.waitForFinished(250);
    }
}

void PrivacyMonitor::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    if (!m_enabled) {
        if (m_pactlProcess.state() != QProcess::NotRunning) {
            m_pactlProcess.kill();
        }
        clearState();
    }
    updateTimerState();
    Q_EMIT enabledChanged();
}

void PrivacyMonitor::setShowAppNames(bool show)
{
    if (m_showAppNames == show) {
        return;
    }
    m_showAppNames = show;
    Q_EMIT showAppNamesChanged();
    Q_EMIT stateChanged();
}

void PrivacyMonitor::setSuspended(bool suspended)
{
    if (m_suspended == suspended) {
        return;
    }
    m_suspended = suspended;
    updateTimerState();
    Q_EMIT suspendedChanged();
}

void PrivacyMonitor::updateTimerState()
{
    if (m_enabled && !m_suspended) {
        if (!m_timer.isActive()) {
            pollNow();
            m_timer.start();
        }
    } else {
        m_timer.stop();
    }
}

void PrivacyMonitor::clearState()
{
    const bool changed = m_micActive || m_cameraActive || !m_micApp.isEmpty() || !m_cameraApp.isEmpty();
    m_micActive = false;
    m_cameraActive = false;
    m_micApp.clear();
    m_cameraApp.clear();
    if (changed) {
        Q_EMIT stateChanged();
    }
}

void PrivacyMonitor::pollNow()
{
    if (!m_enabled || m_suspended) {
        return;
    }
    scanCamera();
    startMicQuery();
}

void PrivacyMonitor::scanCamera()
{
    bool found = false;
    QString appName;
    const QString selfPid = QString::number(static_cast<qint64>(getpid()));

    const QDir procDir(QStringLiteral("/proc"));
    const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &pid : entries) {
        if (!isNumericName(pid) || pid == selfPid) {
            continue;
        }
        const QDir fdDir(QStringLiteral("/proc/%1/fd").arg(pid));
        if (!fdDir.isReadable()) {
            continue;
        }
        const QStringList fds = fdDir.entryList(QDir::NoDotAndDotDot | QDir::Files | QDir::System);
        for (const QString &fd : fds) {
            const QFileInfo fi(fdDir.filePath(fd));
            const QString target = fi.symLinkTarget();
            if (target.startsWith(QLatin1String("/dev/video"))) {
                found = true;
                QFile commFile(QStringLiteral("/proc/%1/comm").arg(pid));
                if (commFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    appName = QString::fromUtf8(commFile.readAll()).trimmed();
                }
                break;
            }
        }
        if (found) {
            break;
        }
    }

    if (m_cameraActive != found || m_cameraApp != appName) {
        m_cameraActive = found;
        m_cameraApp = appName;
        Q_EMIT stateChanged();
    }
}

void PrivacyMonitor::startMicQuery()
{
    if (m_pactlProcess.state() != QProcess::NotRunning) {
        return;
    }
    m_pactlProcess.start(QStringLiteral("pactl"),
                         {QStringLiteral("-f"), QStringLiteral("json"),
                          QStringLiteral("list"), QStringLiteral("source-outputs")});
}

void PrivacyMonitor::handlePactlFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (!m_enabled) {
        return;
    }
    bool found = false;
    QString appName;

    if (exitStatus == QProcess::NormalExit && exitCode == 0) {
        const QByteArray output = m_pactlProcess.readAllStandardOutput();
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(output, &parseError);
        if (parseError.error == QJsonParseError::NoError && doc.isArray()) {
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

                found = true;
                appName = props.value(QStringLiteral("application.name")).toString();
                if (appName.isEmpty()) {
                    appName = props.value(QStringLiteral("application.process.binary")).toString();
                }
                if (appName.isEmpty()) {
                    appName = props.value(QStringLiteral("media.name")).toString();
                }
                break;
            }
        }
    }

    if (m_micActive != found || m_micApp != appName) {
        m_micActive = found;
        m_micApp = appName;
        Q_EMIT stateChanged();
    }
}

void PrivacyMonitor::handlePactlError(QProcess::ProcessError error)
{
    Q_UNUSED(error);
    if (m_micActive || !m_micApp.isEmpty()) {
        m_micActive = false;
        m_micApp.clear();
        Q_EMIT stateChanged();
    }
}
