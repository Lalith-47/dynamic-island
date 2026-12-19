#include "serviceactivitymonitor.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QVariantMap>

#include <algorithm>
#include <cmath>
#include <unistd.h>

namespace {

struct ServiceRule {
    const char *id;
    const char *name;
    const char *accent;
    const char *const *patterns;
    int patternCount;
};

constexpr const char *kAntigravityPatterns[] = {"antigravity-ide", "antigravity", "/bin/agy"};
constexpr const char *kChatGptPatterns[] = {"chatgpt", "openai", "codex"};
constexpr const char *kOpenCodePatterns[] = {"opencode"};
constexpr const char *kClaudePatterns[] = {"claude", "anthropic"};
constexpr const char *kCursorPatterns[] = {"cursor"};
constexpr const char *kGeminiPatterns[] = {"gemini-cli", "gemini"};
constexpr const char *kOllamaPatterns[] = {"ollama"};
constexpr const char *kCopilotPatterns[] = {"copilot"};
constexpr const char *kPerplexityPatterns[] = {"perplexity"};
constexpr const char *kDeepSeekPatterns[] = {"deepseek"};

constexpr ServiceRule kRules[] = {
    {"antigravity", "Antigravity", "#4CC9F0", kAntigravityPatterns, 3},
    {"chatgpt", "ChatGPT", "#10A37F", kChatGptPatterns, 3},
    {"opencode", "OpenCode", "#F59E0B", kOpenCodePatterns, 1},
    {"claude", "Claude", "#D97757", kClaudePatterns, 2},
    {"cursor", "Cursor", "#60A5FA", kCursorPatterns, 1},
    {"gemini", "Gemini", "#8B5CF6", kGeminiPatterns, 2},
    {"ollama", "Ollama", "#E5E7EB", kOllamaPatterns, 1},
    {"copilot", "Copilot", "#38BDF8", kCopilotPatterns, 1},
    {"perplexity", "Perplexity", "#22D3EE", kPerplexityPatterns, 1},
    {"deepseek", "DeepSeek", "#4F46E5", kDeepSeekPatterns, 1},
};

struct AggEntry {
    QString id;
    QString name;
    QString accent;
    double cpuPct = 0.0;
    qint64 rssBytes = 0;
    int procCount = 0;
};

const ServiceRule *matchService(const QString &comm, const QString &cmdline)
{
    const QString cLow = comm.toLower();
    const QString aLow = cmdline.toLower();

    // Exact/comm check for agy so we don't match unrelated paths containing "agy".
    if (cLow == QLatin1String("agy") || aLow.contains(QLatin1String("/bin/agy"))) {
        return &kRules[0];
    }

    // Avoid self-matching our own binary, crashpad handlers, or unrelated grep/shell commands.
    if (cLow == QLatin1String("dynamic-island") || cLow == QLatin1String("bash")
        || cLow == QLatin1String("sh") || cLow == QLatin1String("zsh")
        || cLow == QLatin1String("grep") || cLow == QLatin1String("rg")
        || cLow == QLatin1String("ps") || cLow == QLatin1String("find")
        || cLow.contains(QLatin1String("crashpad"))
        || aLow.contains(QLatin1String("--type=crashpad"))) {
        return nullptr;
    }

    // OpenCode leaves background daemons (`opencode serve --service`, `opencode-pty daemon`)
    // running after the terminal UI closes. Only match the interactive `opencode` CLI/TUI.
    if (cLow.contains(QLatin1String("opencode"))
        && (cLow != QLatin1String("opencode")
            || aLow.contains(QLatin1String("serve"))
            || aLow.contains(QLatin1String("--service"))
            || aLow.contains(QLatin1String("daemon")))) {
        return nullptr;
    }

    for (const ServiceRule &rule : kRules) {
        for (int i = 0; i < rule.patternCount; ++i) {
            const QString pat = QString::fromLatin1(rule.patterns[i]);
            if (cLow.contains(pat) || aLow.contains(pat)) {
                return &rule;
            }
        }
    }
    return nullptr;
}

bool readProcStatTicks(int pid, quint64 &ticksOut)
{
    QFile f(QStringLiteral("/proc/%1/stat").arg(pid));
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray data = f.readAll();
    const int rparen = data.lastIndexOf(')');
    if (rparen < 0 || rparen + 2 >= data.size()) {
        return false;
    }
    const QList<QByteArray> fields = data.mid(rparen + 2).split(' ');
    // After ') ': state(0), ppid(1), ..., utime(11), stime(12)
    if (fields.size() <= 12) {
        return false;
    }
    bool okU = false;
    bool okS = false;
    const quint64 utime = fields.at(11).toULongLong(&okU);
    const quint64 stime = fields.at(12).toULongLong(&okS);
    if (!okU || !okS) {
        return false;
    }
    ticksOut = utime + stime;
    return true;
}

qint64 readProcRssBytes(int pid, long pageSize)
{
    QFile f(QStringLiteral("/proc/%1/statm").arg(pid));
    if (!f.open(QIODevice::ReadOnly)) {
        return 0;
    }
    const QList<QByteArray> parts = f.readAll().trimmed().split(' ');
    if (parts.size() < 2) {
        return 0;
    }
    bool ok = false;
    const qint64 pages = parts.at(1).toLongLong(&ok);
    return ok ? (pages * pageSize) : 0;
}

QString extractSshHost(int pid)
{
    QFile f(QStringLiteral("/proc/%1/cmdline").arg(pid));
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QList<QByteArray> rawArgs = f.read(1024).split('\0');
    static const QStringList kValueFlags = {
        QStringLiteral("-i"), QStringLiteral("-p"), QStringLiteral("-l"),
        QStringLiteral("-o"), QStringLiteral("-F"), QStringLiteral("-J"),
        QStringLiteral("-L"), QStringLiteral("-R"), QStringLiteral("-D"),
        QStringLiteral("-W"), QStringLiteral("-b"), QStringLiteral("-c"),
        QStringLiteral("-e"), QStringLiteral("-m"), QStringLiteral("-S"),
        QStringLiteral("-w"), QStringLiteral("-E"), QStringLiteral("-I"),
        QStringLiteral("-Q"), QStringLiteral("-B"), QStringLiteral("-O"),
    };
    bool skipNext = false;
    for (int i = 1; i < rawArgs.size(); ++i) {
        const QString arg = QString::fromUtf8(rawArgs.at(i)).trimmed();
        if (arg.isEmpty()) {
            continue;
        }
        if (skipNext) {
            skipNext = false;
            continue;
        }
        if (arg == QLatin1String("--")) {
            if (i + 1 < rawArgs.size()) {
                return QString::fromUtf8(rawArgs.at(i + 1)).trimmed();
            }
            return {};
        }
        if (arg.startsWith(QLatin1Char('-'))) {
            if (kValueFlags.contains(arg)) {
                skipNext = true;
            }
            continue;
        }
        return arg;
    }
    return {};
}

QString readProcText(const QString &path, int maxBytes)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    QByteArray raw = f.read(maxBytes);
    raw.replace('\0', ' ');
    return QString::fromUtf8(raw).trimmed();
}

} // namespace

ServiceActivityMonitor::ServiceActivityMonitor(QObject *parent)
    : QObject(parent)
{
    const QString systemLogo = QStringLiteral("/usr/share/pixmaps/antigravity.png");
    const QString ideLogo = QStringLiteral("/usr/share/pixmaps/antigravity-ide.png");
    if (QFileInfo::exists(systemLogo)) {
        m_antigravityLogoUrl = QStringLiteral("file://") + systemLogo;
    } else if (QFileInfo::exists(ideLogo)) {
        m_antigravityLogoUrl = QStringLiteral("file://") + ideLogo;
    }

    const QString chatgptLogo = QStringLiteral("/usr/share/pixmaps/chatgpt.png");
    if (QFileInfo::exists(chatgptLogo)) {
        m_chatgptLogoUrl = QStringLiteral("file://") + chatgptLogo;
    }

    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &ServiceActivityMonitor::poll);
    updateTimerState();
}

void ServiceActivityMonitor::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    Q_EMIT enabledChanged();
    updateTimerState();
}

void ServiceActivityMonitor::setSuspended(bool suspended)
{
    if (m_suspended == suspended) {
        return;
    }
    m_suspended = suspended;
    Q_EMIT suspendedChanged();
    updateTimerState();
}

void ServiceActivityMonitor::updateTimerState()
{
    if (m_enabled && !m_suspended) {
        if (!m_timer.isActive()) {
            poll();
            m_timer.start();
        }
    } else {
        m_timer.stop();
    }
}

void ServiceActivityMonitor::pollNow()
{
    poll();
}

void ServiceActivityMonitor::simulateTaskComplete(const QString &title)
{
    const QString finalTitle = title.isEmpty() ? QStringLiteral("Task completed") : title;
    m_antigravityStatus = finalTitle;
    m_antigravityBusy = false;
    Q_EMIT stateChanged();
    Q_EMIT antigravityTaskCompleted(finalTitle, QStringLiteral("Antigravity finished running"));
}

bool ServiceActivityMonitor::readTotalCpuTicks(quint64 &totalTicks) const
{
    QFile f(QStringLiteral("/proc/stat"));
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray firstLine = f.readLine().trimmed();
    if (!firstLine.startsWith("cpu ")) {
        return false;
    }
    const QList<QByteArray> parts = firstLine.split(' ');
    quint64 sum = 0;
    for (int i = 1; i < parts.size(); ++i) {
        if (parts.at(i).isEmpty()) {
            continue;
        }
        bool ok = false;
        const quint64 v = parts.at(i).toULongLong(&ok);
        if (ok) {
            sum += v;
        }
    }
    totalTicks = sum;
    return sum > 0;
}

qint64 ServiceActivityMonitor::newestMtimeInDir(const QString &path, int maxDepth) const
{
    QFileInfo info(path);
    if (!info.exists()) {
        return 0;
    }
    if (info.isFile()) {
        return info.lastModified().toMSecsSinceEpoch();
    }
    if (maxDepth <= 0) {
        return info.lastModified().toMSecsSinceEpoch();
    }
    qint64 newest = info.lastModified().toMSecsSinceEpoch();
    QDir dir(path);
    const QFileInfoList entries = dir.entryInfoList(
        QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    const int limit = qMin(6, entries.size());
    for (int i = 0; i < limit; ++i) {
        const QFileInfo &e = entries.at(i);
        const qint64 m = e.isDir()
            ? newestMtimeInDir(e.absoluteFilePath(), maxDepth - 1)
            : e.lastModified().toMSecsSinceEpoch();
        if (m > newest) {
            newest = m;
        }
    }
    return newest;
}

bool ServiceActivityMonitor::scanAntigravityTranscript(bool &isWorkingNow, bool &taskJustFinished, bool &lastTaskDone)
{
    isWorkingNow = false;
    taskJustFinished = false;
    lastTaskDone = false;

    const QString brainPath = QDir::homePath() + QStringLiteral("/.gemini/antigravity/brain");
    QDir brainDir(brainPath);
    if (!brainDir.exists()) {
        return false;
    }

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const QFileInfoList convDirs = brainDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Time);
    const int limit = qMin(5, convDirs.size());

    for (int i = 0; i < limit; ++i) {
        const QFileInfo &cinfo = convDirs.at(i);
        const QString convId = cinfo.fileName();
        const QString txPath = cinfo.absoluteFilePath()
            + QStringLiteral("/.system_generated/logs/transcript.jsonl");
        QFileInfo txInfo(txPath);
        if (!txInfo.exists() || txInfo.size() == 0) {
            continue;
        }

        const qint64 mtimeMs = txInfo.lastModified().toMSecsSinceEpoch();
        // Reuse cached working state while the transcript file hasn't changed,
        // so the Antigravity logo stays visible throughout thinking/running steps.
        if (m_transcriptSeeded && m_lastConvMtimeMs.value(convId, 0) == mtimeMs) {
            if (m_convWorkingByConv.value(convId, false) && mtimeMs >= nowMs - 120000) {
                isWorkingNow = true;
            } else if (!m_convWorkingByConv.value(convId, false) && m_notifiedStepsByConv.contains(convId)) {
                lastTaskDone = true;
            }
            continue;
        }
        m_lastConvMtimeMs.insert(convId, mtimeMs);

        QFile f(txPath);
        if (!f.open(QIODevice::ReadOnly)) {
            continue;
        }
        const qint64 readSize = qMin<qint64>(txInfo.size(), 65536);
        f.seek(txInfo.size() - readSize);
        const QByteArray tail = f.read(readSize);
        const QList<QByteArray> lines = tail.split('\n');

        QByteArray lastLine;
        for (int li = lines.size() - 1; li >= 0; --li) {
            const QByteArray trimmed = lines.at(li).trimmed();
            if (!trimmed.isEmpty() && trimmed.startsWith('{') && trimmed.endsWith('}')) {
                lastLine = trimmed;
                break;
            }
        }
        if (lastLine.isEmpty()) {
            continue;
        }

        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(lastLine, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            continue;
        }

        const QJsonObject obj = doc.object();
        const QString type = obj.value(QStringLiteral("type")).toString();
        const QString status = obj.value(QStringLiteral("status")).toString();
        const int stepIndex = obj.value(QStringLiteral("step_index")).toInt(-1);
        const QJsonArray toolCalls = obj.value(QStringLiteral("tool_calls")).toArray();

        const bool isFinalDone = (type == QLatin1String("PLANNER_RESPONSE"))
            && (status == QLatin1String("DONE"))
            && toolCalls.isEmpty();

        const bool wasWorking = m_convWorkingByConv.value(convId, false);
        if (isFinalDone && stepIndex >= 0) {
            m_convWorkingByConv.insert(convId, false);
            lastTaskDone = true;
            if (!m_transcriptSeeded || !wasWorking) {
                // Only fire completion when a conversation genuinely transitioned
                // from working -> DONE (never on startup, reopened old chats, or metadata touches).
                m_notifiedStepsByConv.insert(convId, stepIndex);
            } else if (stepIndex > m_notifiedStepsByConv.value(convId, -1)) {
                m_notifiedStepsByConv.insert(convId, stepIndex);
                taskJustFinished = true;
            }
        } else if (mtimeMs >= nowMs - 120000) {
            m_convWorkingByConv.insert(convId, true);
            isWorkingNow = true;
        } else {
            m_convWorkingByConv.insert(convId, false);
        }
    }

    m_transcriptSeeded = true;
    return true;
}

void ServiceActivityMonitor::poll()
{
    quint64 totalTicks = 0;
    const bool haveTotal = readTotalCpuTicks(totalTicks);
    const quint64 deltaTotal = (haveTotal && m_prevTotalTicks > 0 && totalTicks > m_prevTotalTicks)
        ? (totalTicks - m_prevTotalTicks)
        : 0;
    if (haveTotal) {
        m_prevTotalTicks = totalTicks;
    }

    const long pageSize = sysconf(_SC_PAGESIZE);
    const int numCpus = std::max(1, static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN)));

    QHash<int, quint64> nextPidTicks;
    QHash<QString, AggEntry> agg;

    QDir procDir(QStringLiteral("/proc"));
    const QStringList entries = procDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    int sshCount = 0;
    QString sshHost;
    for (const QString &entry : entries) {
        bool ok = false;
        const int pid = entry.toInt(&ok);
        if (!ok || pid <= 0) {
            continue;
        }
        const QString comm = readProcText(QStringLiteral("/proc/%1/comm").arg(pid), 64);
        if (comm.isEmpty()) {
            continue;
        }
        if (comm == QLatin1String("ssh")) {
            sshCount++;
            if (sshHost.isEmpty()) {
                sshHost = extractSshHost(pid);
            }
            continue;
        }
        const QString cmdline = readProcText(QStringLiteral("/proc/%1/cmdline").arg(pid), 512);
        const ServiceRule *rule = matchService(comm, cmdline);
        if (!rule) {
            continue;
        }

        const QString key = QString::fromLatin1(rule->id);
        auto &slot = agg[key];
        if (slot.id.isEmpty()) {
            slot.id = key;
            slot.name = QString::fromLatin1(rule->name);
            slot.accent = QString::fromLatin1(rule->accent);
        }
        slot.procCount++;
        slot.rssBytes += readProcRssBytes(pid, pageSize);

        quint64 pidTicks = 0;
        if (readProcStatTicks(pid, pidTicks)) {
            nextPidTicks.insert(pid, pidTicks);
            if (deltaTotal > 0 && m_prevPidTicks.contains(pid)) {
                const quint64 prev = m_prevPidTicks.value(pid);
                if (pidTicks >= prev) {
                    const double frac = static_cast<double>(pidTicks - prev) / static_cast<double>(deltaTotal);
                    slot.cpuPct += frac * 100.0 * static_cast<double>(numCpus);
                }
            }
        }
    }
    m_prevPidTicks = nextPidTicks;

    QList<AggEntry> sorted = agg.values();
    std::sort(sorted.begin(), sorted.end(), [](const AggEntry &a, const AggEntry &b) {
        if (a.cpuPct != b.cpuPct) {
            return a.cpuPct > b.cpuPct;
        }
        return a.rssBytes > b.rssBytes;
    });

    bool agRunning = false;
    double agCpu = 0.0;
    int agMemMb = 0;

    bool cgRunning = false;
    double cgCpu = 0.0;

    bool ocRunning = false;

    QVariantList out;
    QString topName;
    QString topAccent;
    double topCpu = 0.0;
    int topMem = 0;

    for (const AggEntry &e : sorted) {
        const int memMb = static_cast<int>(e.rssBytes / (1024 * 1024));
        const double roundedCpu = std::round(e.cpuPct * 10.0) / 10.0;

        if (e.id == QLatin1String("antigravity")) {
            agRunning = true;
            agCpu = roundedCpu;
            agMemMb = memMb;
        } else if (e.id == QLatin1String("chatgpt")) {
            cgRunning = true;
            cgCpu = roundedCpu;
        } else if (e.id == QLatin1String("opencode")) {
            ocRunning = true;
        }

        const bool active = roundedCpu >= 0.5 || memMb >= 80;
        QVariantMap row;
        row.insert(QStringLiteral("id"), e.id);
        row.insert(QStringLiteral("name"), e.name);
        row.insert(QStringLiteral("accent"), e.accent);
        row.insert(QStringLiteral("cpuPct"), roundedCpu);
        row.insert(QStringLiteral("memMb"), memMb);
        row.insert(QStringLiteral("procCount"), e.procCount);
        row.insert(QStringLiteral("active"), active);
        out.append(row);

        if (topName.isEmpty() && active) {
            topName = e.name;
            topAccent = e.accent;
            topCpu = roundedCpu;
            topMem = memMb;
        }
    }

    bool txWorking = false;
    bool fireCompleted = false;
    bool lastTaskDone = false;
    scanAntigravityTranscript(txWorking, fireCompleted, lastTaskDone);

    const bool agBusyNow = agRunning && txWorking;
    const bool agFinishedNow = agRunning && !agBusyNow && (fireCompleted || lastTaskDone || m_antigravityFinished);

    // ChatGPT / Codex activity detection (session/WAL mtime delta + CPU threshold)
    const QString home = QDir::homePath();
    const qint64 codexMtime = std::max({
        newestMtimeInDir(home + QStringLiteral("/.codex/sessions"), 4),
        newestMtimeInDir(home + QStringLiteral("/.codex/thread_history_1.sqlite-wal"), 0),
        newestMtimeInDir(home + QStringLiteral("/.codex/state_5.sqlite-wal"), 0)
    });
    const bool codexChanged = m_activitySeeded && codexMtime > m_lastCodexMtimeMs && m_lastCodexMtimeMs > 0;
    if (codexMtime > m_lastCodexMtimeMs) {
        m_lastCodexMtimeMs = codexMtime;
    }

    bool cgBusyNow = m_chatgptBusy;
    bool cgFinishedNow = m_chatgptFinished;
    bool cgFireCompleted = false;
    if (!cgRunning) {
        cgBusyNow = false;
        cgFinishedNow = false;
        m_chatgptIdlePolls = 0;
    } else if (codexChanged || cgCpu >= 12.0) {
        cgBusyNow = true;
        cgFinishedNow = false;
        m_chatgptIdlePolls = 0;
    } else if (m_chatgptBusy) {
        m_chatgptIdlePolls++;
        if (m_chatgptIdlePolls >= 2) {
            cgBusyNow = false;
            cgFinishedNow = true;
            cgFireCompleted = true;
            m_chatgptIdlePolls = 0;
        }
    }

    // OpenCode terminal activity detection (DB/WAL mtime + size delta only;
    // idle OpenCode TUI + service uses ~5-7% CPU so CPU thresholds cause false yellows).
    const QFileInfo ocWalInfo(home + QStringLiteral("/.local/share/opencode/opencode.db-wal"));
    const QFileInfo ocDbInfo(home + QStringLiteral("/.local/share/opencode/opencode.db"));
    const qint64 ocMtime = std::max(
        ocWalInfo.exists() ? ocWalInfo.lastModified().toMSecsSinceEpoch() : 0,
        ocDbInfo.exists() ? ocDbInfo.lastModified().toMSecsSinceEpoch() : 0);
    const qint64 ocSize = (ocWalInfo.exists() ? ocWalInfo.size() : 0)
        + (ocDbInfo.exists() ? ocDbInfo.size() : 0);
    const bool ocChanged = m_activitySeeded
        && ((ocMtime > m_lastOpencodeMtimeMs && m_lastOpencodeMtimeMs > 0)
            || (ocSize != m_lastOpencodeSize && m_lastOpencodeSize > 0));
    if (ocMtime > m_lastOpencodeMtimeMs) {
        m_lastOpencodeMtimeMs = ocMtime;
    }
    m_lastOpencodeSize = ocSize;

    bool ocBusyNow = m_opencodeBusy;
    bool ocFinishedNow = m_opencodeFinished;
    bool ocFireCompleted = false;
    if (!ocRunning) {
        ocBusyNow = false;
        ocFinishedNow = false;
        m_opencodeIdlePolls = 0;
    } else if (ocChanged) {
        ocBusyNow = true;
        ocFinishedNow = false;
        m_opencodeIdlePolls = 0;
    } else if (m_opencodeBusy) {
        m_opencodeIdlePolls++;
        if (m_opencodeIdlePolls >= 2) {
            ocBusyNow = false;
            ocFinishedNow = true;
            ocFireCompleted = true;
            m_opencodeIdlePolls = 0;
        }
    } else if (!m_activitySeeded && ocMtime > 0) {
        // Baseline on startup when OpenCode already has an existing session DB.
        ocFinishedNow = true;
    }

    const bool sshActiveNow = (sshCount > 0);

    m_activitySeeded = true;

    const bool hasAny = !topName.isEmpty();
    const QString agStatus = fireCompleted
        ? QStringLiteral("Task completed")
        : (agBusyNow ? QStringLiteral("Running task…")
                     : (agRunning ? QStringLiteral("Active") : QStringLiteral("Offline")));

    QVariantList bubbles;
    auto addBubble = [&bubbles](const QString &id, const QString &name, const QString &accent,
                                const QString &logoUrl, bool running, bool busy, bool finished) {
        if (!running) {
            return;
        }
        QVariantMap b;
        b.insert(QStringLiteral("id"), id);
        b.insert(QStringLiteral("name"), name);
        b.insert(QStringLiteral("accent"), accent);
        b.insert(QStringLiteral("logoUrl"), logoUrl);
        b.insert(QStringLiteral("running"), running);
        b.insert(QStringLiteral("busy"), busy);
        b.insert(QStringLiteral("finished"), finished);
        b.insert(QStringLiteral("status"), busy ? QStringLiteral("Working")
                                                : (finished ? QStringLiteral("Finished") : QStringLiteral("Idle")));
        bubbles.append(b);
    };

    addBubble(QStringLiteral("antigravity"), QStringLiteral("Antigravity"), QStringLiteral("#4CC9F0"),
              m_antigravityLogoUrl, agRunning, agBusyNow, agFinishedNow);
    addBubble(QStringLiteral("chatgpt"), QStringLiteral("ChatGPT"), QStringLiteral("#10A37F"),
              m_chatgptLogoUrl, cgRunning, cgBusyNow, cgFinishedNow);
    addBubble(QStringLiteral("opencode"), QStringLiteral("OpenCode"), QStringLiteral("#F59E0B"),
              QString(), ocRunning, ocBusyNow, ocFinishedNow);
    if (sshActiveNow) {
        QVariantMap b;
        b.insert(QStringLiteral("id"), QStringLiteral("ssh"));
        b.insert(QStringLiteral("name"), sshHost.isEmpty() ? QStringLiteral("SSH") : sshHost);
        b.insert(QStringLiteral("accent"), QStringLiteral("#38BDF8"));
        b.insert(QStringLiteral("logoUrl"), QString());
        b.insert(QStringLiteral("running"), true);
        b.insert(QStringLiteral("busy"), false);
        b.insert(QStringLiteral("finished"), true);
        b.insert(QStringLiteral("status"), QStringLiteral("SSH Connected"));
        bubbles.append(b);
    }

    const bool changed = (m_hasActiveService != hasAny)
        || (m_activeServices != out)
        || (m_topServiceName != topName)
        || (m_topServiceAccent != topAccent)
        || (m_topServiceCpu != topCpu)
        || (m_topServiceMemMb != topMem)
        || (m_antigravityRunning != agRunning)
        || (m_antigravityBusy != agBusyNow)
        || (m_antigravityFinished != agFinishedNow)
        || (m_antigravityCpu != agCpu)
        || (m_antigravityMemMb != agMemMb)
        || (m_antigravityStatus != agStatus)
        || (m_chatgptRunning != cgRunning)
        || (m_chatgptBusy != cgBusyNow)
        || (m_chatgptFinished != cgFinishedNow)
        || (m_opencodeRunning != ocRunning)
        || (m_opencodeBusy != ocBusyNow)
        || (m_opencodeFinished != ocFinishedNow)
        || (m_sshActive != sshActiveNow)
        || (m_sshHost != sshHost)
        || (m_sshCount != sshCount)
        || (m_bubbleServices != bubbles);

    m_hasActiveService = hasAny;
    m_activeServices = out;
    m_topServiceName = topName;
    m_topServiceAccent = topAccent;
    m_topServiceCpu = topCpu;
    m_topServiceMemMb = topMem;
    m_antigravityRunning = agRunning;
    m_antigravityBusy = agBusyNow;
    m_antigravityFinished = agFinishedNow;
    m_antigravityCpu = agCpu;
    m_antigravityMemMb = agMemMb;
    m_antigravityStatus = agStatus;
    m_chatgptRunning = cgRunning;
    m_chatgptBusy = cgBusyNow;
    m_chatgptFinished = cgFinishedNow;
    m_opencodeRunning = ocRunning;
    m_opencodeBusy = ocBusyNow;
    m_opencodeFinished = ocFinishedNow;
    m_sshActive = sshActiveNow;
    m_sshHost = sshHost;
    m_sshCount = sshCount;
    m_bubbleServices = bubbles;

    if (changed) {
        Q_EMIT stateChanged();
    }
    if (fireCompleted) {
        Q_EMIT antigravityTaskCompleted(QStringLiteral("Completed"),
                                         QStringLiteral("Antigravity"));
        Q_EMIT aiTaskCompleted(QStringLiteral("antigravity"), QStringLiteral("Antigravity"),
                               QStringLiteral("Completed"),
                               QStringLiteral("Antigravity"));
    }
    if (cgFireCompleted) {
        Q_EMIT aiTaskCompleted(QStringLiteral("chatgpt"), QStringLiteral("ChatGPT"),
                               QStringLiteral("Completed"),
                               QStringLiteral("ChatGPT"));
    }
    if (ocFireCompleted) {
        Q_EMIT aiTaskCompleted(QStringLiteral("opencode"), QStringLiteral("OpenCode"),
                               QStringLiteral("Completed"),
                               QStringLiteral("OpenCode"));
    }
}
