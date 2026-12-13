#pragma once

#include <QObject>
#include <QString>

class QTimer;

/**
 * Tracks the default audio sink volume and mute state.
 * Uses `wpctl` (PipeWire) and falls back to `pactl` (PulseAudio).
 */
class VolumeMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int volume READ volume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY mutedChanged)
    Q_PROPERTY(QString iconName READ iconName NOTIFY volumeChanged)

public:
    explicit VolumeMonitor(QObject *parent = nullptr);

    int volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    QString iconName() const;

    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void toggleMute();

    void refresh();

Q_SIGNALS:
    void volumeChanged();
    void mutedChanged();

private:
    void update(int volume, bool muted);
    bool runWpctl(const QStringList &arguments, QString *output) const;
    bool runPactl(const QStringList &arguments, QString *output) const;

    int m_volume = 0;
    bool m_muted = false;
    QTimer *m_timer = nullptr;
};
