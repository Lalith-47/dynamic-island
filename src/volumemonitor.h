#pragma once

#include <QObject>
#include <QString>

class QProcess;
class QTimer;

/**
 * Tracks and controls the default audio sink volume and mute state.
 * Uses `wpctl` (PipeWire) and falls back to `pactl` (PulseAudio).
 */
class VolumeMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int volume READ volume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY mutedChanged)
    Q_PROPERTY(QString iconName READ iconName NOTIFY volumeChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceNameChanged)

public:
    explicit VolumeMonitor(QObject *parent = nullptr);

    int volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    QString iconName() const;
    QString deviceName() const { return m_deviceName; }

    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void openSettings();

    void refresh();

Q_SIGNALS:
    void volumeChanged();
    void mutedChanged();
    void deviceNameChanged();
    void volumeHud(int volume, bool muted, const QString &iconName);

private:
    void update(int volume, bool muted);
    void refreshDeviceName();
    void applyPendingVolume();
    bool runWpctl(const QStringList &arguments, QString *output) const;
    bool runPactl(const QStringList &arguments, QString *output) const;

    int m_volume = 0;
    bool m_muted = false;
    QString m_deviceName;
    bool m_initialized = false;
    int m_pendingVolume = -1;
    QTimer *m_timer = nullptr;
    QTimer *m_deviceTimer = nullptr;
    QTimer *m_applyTimer = nullptr;
};
