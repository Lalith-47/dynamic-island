#pragma once

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>

class QProcess;
class QTimer;

/**
 * Lightweight 5-band audio spectrum monitor via PipeWire/PulseAudio `parec`.
 * Only spawns `parec` while `active` is true, and smoothly decays to zero
 * when paused or idle.
 */
class AudioMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool hasSignal READ hasSignal NOTIFY hasSignalChanged)
    Q_PROPERTY(QVariantList levels READ levels NOTIFY levelsChanged)

public:
    explicit AudioMonitor(QObject *parent = nullptr);
    ~AudioMonitor() override;

    bool active() const { return m_active; }
    bool hasSignal() const { return m_hasSignal; }
    QVariantList levels() const { return m_levels; }

    void setActive(bool active);

Q_SIGNALS:
    void activeChanged();
    void hasSignalChanged();
    void levelsChanged();

private slots:
    void onReadyRead();
    void onProcessFinished();
    void onDecayTick();

private:
    void startCapture();
    void stopCapture();
    void processFrame(const qint16 *samples, int count);

    bool m_active = false;
    bool m_hasSignal = false;
    QVariantList m_levels;
    double m_bands[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
    double m_hannWindow[256] = {};
    double m_goertzelCoeff[5] = {};
    QByteArray m_buffer;
    QProcess *m_process = nullptr;
    QTimer *m_decayTimer = nullptr;
    QElapsedTimer m_lastSignalTimer;
};
