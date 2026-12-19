#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

/**
 * Lightweight /proc-based monitor for:
 *  1. AI & assistant services using CPU/RAM (ChatGPT, Claude, Cursor, Gemini, Ollama, Copilot, etc.)
 *  2. Antigravity IDE / agy running processes and task-completion transitions
 *     (detects active work via CPU + ~/.gemini/antigravity/conversations mtime/size,
 *      then emits antigravityTaskCompleted when work finishes).
 *
 * Polling runs every 2000ms and stops immediately when disabled or suspended.
 */
class ServiceActivityMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    Q_PROPERTY(bool hasActiveService READ hasActiveService NOTIFY stateChanged)
    Q_PROPERTY(QVariantList activeServices READ activeServices NOTIFY stateChanged)
    Q_PROPERTY(QString topServiceName READ topServiceName NOTIFY stateChanged)
    Q_PROPERTY(QString topServiceAccent READ topServiceAccent NOTIFY stateChanged)
    Q_PROPERTY(double topServiceCpu READ topServiceCpu NOTIFY stateChanged)
    Q_PROPERTY(int topServiceMemMb READ topServiceMemMb NOTIFY stateChanged)
    Q_PROPERTY(bool antigravityRunning READ antigravityRunning NOTIFY stateChanged)
    Q_PROPERTY(bool antigravityBusy READ antigravityBusy NOTIFY stateChanged)
    Q_PROPERTY(double antigravityCpu READ antigravityCpu NOTIFY stateChanged)
    Q_PROPERTY(int antigravityMemMb READ antigravityMemMb NOTIFY stateChanged)
    Q_PROPERTY(QString antigravityStatus READ antigravityStatus NOTIFY stateChanged)
    Q_PROPERTY(QString antigravityLogoUrl READ antigravityLogoUrl CONSTANT)
    Q_PROPERTY(QString chatgptLogoUrl READ chatgptLogoUrl CONSTANT)
    Q_PROPERTY(QVariantList bubbleServices READ bubbleServices NOTIFY stateChanged)
    Q_PROPERTY(bool chatgptBusy READ chatgptBusy NOTIFY stateChanged)
    Q_PROPERTY(bool chatgptFinished READ chatgptFinished NOTIFY stateChanged)
    Q_PROPERTY(bool opencodeBusy READ opencodeBusy NOTIFY stateChanged)
    Q_PROPERTY(bool opencodeFinished READ opencodeFinished NOTIFY stateChanged)
    Q_PROPERTY(bool sshActive READ sshActive NOTIFY stateChanged)
    Q_PROPERTY(QString sshHost READ sshHost NOTIFY stateChanged)
    Q_PROPERTY(int sshCount READ sshCount NOTIFY stateChanged)

public:
    explicit ServiceActivityMonitor(QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    bool suspended() const { return m_suspended; }
    void setSuspended(bool suspended);

    bool hasActiveService() const { return m_hasActiveService; }
    QVariantList activeServices() const { return m_activeServices; }
    QString topServiceName() const { return m_topServiceName; }
    QString topServiceAccent() const { return m_topServiceAccent; }
    double topServiceCpu() const { return m_topServiceCpu; }
    int topServiceMemMb() const { return m_topServiceMemMb; }

    bool antigravityRunning() const { return m_antigravityRunning; }
    bool antigravityBusy() const { return m_antigravityBusy; }
    double antigravityCpu() const { return m_antigravityCpu; }
    int antigravityMemMb() const { return m_antigravityMemMb; }
    QString antigravityStatus() const { return m_antigravityStatus; }
    QString antigravityLogoUrl() const { return m_antigravityLogoUrl; }
    QString chatgptLogoUrl() const { return m_chatgptLogoUrl; }
    QVariantList bubbleServices() const { return m_bubbleServices; }
    bool chatgptBusy() const { return m_chatgptBusy; }
    bool chatgptFinished() const { return m_chatgptFinished; }
    bool opencodeBusy() const { return m_opencodeBusy; }
    bool opencodeFinished() const { return m_opencodeFinished; }
    bool sshActive() const { return m_sshActive; }
    QString sshHost() const { return m_sshHost; }
    int sshCount() const { return m_sshCount; }

    Q_INVOKABLE void pollNow();
    Q_INVOKABLE void simulateTaskComplete(const QString &title = QString());

Q_SIGNALS:
    void enabledChanged();
    void suspendedChanged();
    void stateChanged();
    void antigravityTaskCompleted(const QString &title, const QString &subtitle);
    void aiTaskCompleted(const QString &serviceId, const QString &serviceName,
                         const QString &title, const QString &subtitle);

private:
    void updateTimerState();
    void poll();
    bool readTotalCpuTicks(quint64 &totalTicks) const;
    bool scanAntigravityTranscript(bool &isWorkingNow, bool &taskJustFinished, bool &lastTaskDone);
    qint64 newestMtimeInDir(const QString &path, int maxDepth) const;

    bool m_enabled = true;
    bool m_suspended = false;

    bool m_hasActiveService = false;
    QVariantList m_activeServices;
    QString m_topServiceName;
    QString m_topServiceAccent;
    double m_topServiceCpu = 0.0;
    int m_topServiceMemMb = 0;

    bool m_antigravityRunning = false;
    bool m_antigravityBusy = false;
    double m_antigravityCpu = 0.0;
    int m_antigravityMemMb = 0;
    QString m_antigravityStatus;
    QString m_antigravityLogoUrl;
    QString m_chatgptLogoUrl;
    QVariantList m_bubbleServices;

    bool m_antigravityFinished = false;
    bool m_chatgptRunning = false;
    bool m_chatgptBusy = false;
    bool m_chatgptFinished = false;
    int m_chatgptIdlePolls = 0;
    qint64 m_lastCodexMtimeMs = 0;

    bool m_opencodeRunning = false;
    bool m_opencodeBusy = false;
    bool m_opencodeFinished = false;
    int m_opencodeIdlePolls = 0;
    qint64 m_lastOpencodeMtimeMs = 0;
    qint64 m_lastOpencodeSize = 0;

    bool m_sshActive = false;
    QString m_sshHost;
    int m_sshCount = 0;

    bool m_activitySeeded = false;

    quint64 m_prevTotalTicks = 0;
    QHash<int, quint64> m_prevPidTicks;
    bool m_transcriptSeeded = false;
    QHash<QString, int> m_notifiedStepsByConv;
    QHash<QString, qint64> m_lastConvMtimeMs;
    QHash<QString, bool> m_convWorkingByConv;

    QTimer m_timer;
};
