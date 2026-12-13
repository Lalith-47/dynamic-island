#pragma once

#include <QObject>
#include <QVariantList>

class QTimer;

/**
 * Full audio device/stream control via PulseAudio (`pactl -f json list`):
 * output devices, input devices and per-application playback streams, with
 * volume and mute control and default-device switching.
 */
class AudioController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList sinks READ sinks NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList sources READ sources NOTIFY devicesChanged)
    Q_PROPERTY(QVariantList streams READ streams NOTIFY streamsChanged)
    Q_PROPERTY(bool raiseMaxVolume READ raiseMaxVolume WRITE setRaiseMaxVolume
               NOTIFY raiseMaxVolumeChanged)

public:
    explicit AudioController(QObject *parent = nullptr);

    QVariantList sinks() const { return m_sinks; }
    QVariantList sources() const { return m_sources; }
    QVariantList streams() const { return m_streams; }
    bool raiseMaxVolume() const { return m_raiseMaxVolume; }
    void setRaiseMaxVolume(bool enabled);

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setDefaultSink(const QString &name);
    Q_INVOKABLE void setDefaultSource(const QString &name);
    Q_INVOKABLE void setSinkVolume(int index, int percent);
    Q_INVOKABLE void setSourceVolume(int index, int percent);
    Q_INVOKABLE void setStreamVolume(int index, int percent);
    Q_INVOKABLE void toggleSinkMute(int index);
    Q_INVOKABLE void toggleSourceMute(int index);
    Q_INVOKABLE void toggleStreamMute(int index);

Q_SIGNALS:
    void devicesChanged();
    void streamsChanged();
    void raiseMaxVolumeChanged();

private:
    void poll();
    void applyCommand(const QStringList &arguments);

    QTimer *m_timer = nullptr;
    bool m_busy = false;
    bool m_raiseMaxVolume = false;
    QVariantList m_sinks;
    QVariantList m_sources;
    QVariantList m_streams;
};
