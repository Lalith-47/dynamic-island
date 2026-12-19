#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QString>
#include <QTimer>
#include <QVector>

/**
 * Native Linux Wispr Flow monitor.
 *
 * Non-invasively detects when the user triggers Wispr Flow's global shortcut
 * (e.g. Ctrl+Space) by reading ~/.config/Wispr Flow/linux-helper-approved-shortcuts
 * and watching ~/.config/Wispr Flow/linux-helper-keys-down, combined with
 * PipeWire/PulseAudio source-output detection via `pactl`.
 *
 * Never registers or steals Ctrl+Space from Wispr Flow.
 */
class WisprFlowMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    Q_PROPERTY(bool running READ running NOTIFY stateChanged)
    Q_PROPERTY(bool listening READ listening NOTIFY stateChanged)
    Q_PROPERTY(bool micCapturing READ micCapturing NOTIFY stateChanged)
    Q_PROPERTY(QString logoUrl READ logoUrl CONSTANT)
    Q_PROPERTY(QString shortcutLabel READ shortcutLabel NOTIFY stateChanged)

public:
    explicit WisprFlowMonitor(QObject *parent = nullptr);
    ~WisprFlowMonitor() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    bool suspended() const { return m_suspended; }
    void setSuspended(bool suspended);

    bool running() const { return m_running; }
    bool listening() const { return m_listening; }
    bool micCapturing() const { return m_micCapturing; }
    QString logoUrl() const { return m_logoUrl; }
    QString shortcutLabel() const { return m_shortcutLabel; }

    Q_INVOKABLE void simulateListening(bool active);

Q_SIGNALS:
    void enabledChanged();
    void suspendedChanged();
    void stateChanged();

private:
    void resolveLogo();
    void loadShortcuts();
    void updateTimers();
    void checkProcess();
    void checkKeysDown();
    void startMicQuery();
    void handlePactlFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void handlePactlError(QProcess::ProcessError error);
    void recomputeListening();
    void ensureKeysWatcher();
    bool matchesChord(const QSet<int> &keysDown, const QVector<int> &chord) const;
    QString formatChord(const QVector<int> &chord) const;

    bool m_enabled = true;
    bool m_suspended = false;
    bool m_running = false;
    bool m_listening = false;
    bool m_micCapturing = false;
    bool m_shortcutActive = false;
    bool m_simulated = false;
    bool m_prevChordDown = false;
    qint64 m_lastKeysMtimeMs = 0;

    QString m_configDir;
    QString m_approvedPath;
    QString m_keysDownPath;
    QString m_logoUrl;
    QString m_shortcutLabel = QStringLiteral("Ctrl+Space");

    QVector<QVector<int>> m_triggerChords; // ptt + popo VK chords
    QVector<int> m_dismissKeys;

    QFileSystemWatcher m_watcher;
    QTimer m_procTimer;
    QTimer m_keyTimer;
    QTimer m_micTimer;
    QTimer m_graceTimer;
    QProcess m_pactlProcess;
};
