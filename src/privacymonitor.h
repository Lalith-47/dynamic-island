#pragma once

#include <QObject>
#include <QProcess>
#include <QString>
#include <QTimer>

/**
 * Low-rate microphone and camera usage detector.
 *
 * - Camera: scans readable /proc/<pid>/fd entries (no root required) for open
 *   /dev/video* handles and resolves /proc/<pid>/comm.
 * - Microphone: runs `pactl -f json list source-outputs` asynchronously and
 *   ignores monitor sources.
 *
 * Polling (3000ms) stops immediately when disabled or suspended.
 */
class PrivacyMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool showAppNames READ showAppNames WRITE setShowAppNames NOTIFY showAppNamesChanged)
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    Q_PROPERTY(bool micActive READ micActive NOTIFY stateChanged)
    Q_PROPERTY(bool cameraActive READ cameraActive NOTIFY stateChanged)
    Q_PROPERTY(QString micApp READ micApp NOTIFY stateChanged)
    Q_PROPERTY(QString cameraApp READ cameraApp NOTIFY stateChanged)

public:
    explicit PrivacyMonitor(QObject *parent = nullptr);
    ~PrivacyMonitor() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    bool showAppNames() const { return m_showAppNames; }
    void setShowAppNames(bool show);

    bool suspended() const { return m_suspended; }
    void setSuspended(bool suspended);

    bool micActive() const { return m_micActive; }
    bool cameraActive() const { return m_cameraActive; }
    QString micApp() const { return (m_showAppNames && m_micActive) ? m_micApp : QString(); }
    QString cameraApp() const { return (m_showAppNames && m_cameraActive) ? m_cameraApp : QString(); }

    Q_INVOKABLE void pollNow();

Q_SIGNALS:
    void enabledChanged();
    void showAppNamesChanged();
    void suspendedChanged();
    void stateChanged();

private:
    void updateTimerState();
    void scanCamera();
    void startMicQuery();
    void handlePactlFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void handlePactlError(QProcess::ProcessError error);
    void clearState();

    bool m_enabled = true;
    bool m_showAppNames = true;
    bool m_suspended = false;

    bool m_micActive = false;
    bool m_cameraActive = false;
    QString m_micApp;
    QString m_cameraApp;

    QTimer m_timer;
    QProcess m_pactlProcess;
};
