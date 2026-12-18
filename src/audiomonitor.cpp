#include "audiomonitor.h"

#include <QProcess>
#include <QTimer>

#include <algorithm>
#include <cmath>

namespace {
constexpr int kSampleRate = 16000;
constexpr int kFrameSamples = 256;
constexpr double kTargetFreqs[5] = {90.0, 220.0, 540.0, 1350.0, 3200.0};
}

AudioMonitor::AudioMonitor(QObject *parent)
    : QObject(parent)
{
    m_levels = {0.0, 0.0, 0.0, 0.0, 0.0};

    for (int i = 0; i < kFrameSamples; ++i) {
        m_hannWindow[i] = 0.5 * (1.0 - std::cos(2.0 * M_PI * i / double(kFrameSamples - 1)));
    }
    for (int b = 0; b < 5; ++b) {
        const double omega = 2.0 * M_PI * kTargetFreqs[b] / double(kSampleRate);
        m_goertzelCoeff[b] = 2.0 * std::cos(omega);
    }

    m_decayTimer = new QTimer(this);
    m_decayTimer->setInterval(40);
    connect(m_decayTimer, &QTimer::timeout, this, &AudioMonitor::onDecayTick);
}

AudioMonitor::~AudioMonitor()
{
    stopCapture();
}

void AudioMonitor::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    Q_EMIT activeChanged();

    if (m_active) {
        startCapture();
    } else {
        stopCapture();
    }
}

void AudioMonitor::startCapture()
{
    if (m_process) {
        return;
    }
    m_buffer.clear();
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &AudioMonitor::onReadyRead);
    connect(m_process, &QProcess::finished, this, &AudioMonitor::onProcessFinished);

    m_process->start(QStringLiteral("parec"), {
        QStringLiteral("--format=s16le"),
        QStringLiteral("--rate=16000"),
        QStringLiteral("--channels=1"),
        QStringLiteral("--latency-msec=40"),
        QStringLiteral("--process-time-msec=20"),
        QStringLiteral("--device=@DEFAULT_MONITOR@"),
    });
    m_decayTimer->start();
}

void AudioMonitor::stopCapture()
{
    if (m_process) {
        m_process->disconnect(this);
        m_process->terminate();
        if (!m_process->waitForFinished(250)) {
            m_process->kill();
            m_process->waitForFinished(150);
        }
        m_process->deleteLater();
        m_process = nullptr;
    }
    m_buffer.clear();
    if (m_hasSignal) {
        m_hasSignal = false;
        Q_EMIT hasSignalChanged();
    }
}

void AudioMonitor::onProcessFinished()
{
    if (m_process) {
        m_process->deleteLater();
        m_process = nullptr;
    }
    if (m_hasSignal) {
        m_hasSignal = false;
        Q_EMIT hasSignalChanged();
    }
}

void AudioMonitor::onReadyRead()
{
    if (!m_process) {
        return;
    }
    m_buffer.append(m_process->readAllStandardOutput());
    const int frameBytes = kFrameSamples * int(sizeof(qint16));
    while (m_buffer.size() >= frameBytes) {
        const auto *samples = reinterpret_cast<const qint16 *>(m_buffer.constData());
        processFrame(samples, kFrameSamples);
        m_buffer.remove(0, frameBytes);
    }
}

void AudioMonitor::processFrame(const qint16 *samples, int count)
{
    double peak = 0.0;
    for (int i = 0; i < count; ++i) {
        peak = std::max(peak, std::abs(samples[i] / 32768.0));
    }

    if (peak > 0.004) {
        m_lastSignalTimer.restart();
        if (!m_hasSignal) {
            m_hasSignal = true;
            Q_EMIT hasSignalChanged();
        }
    }

    bool changed = false;
    for (int b = 0; b < 5; ++b) {
        const double coeff = m_goertzelCoeff[b];
        double q0 = 0.0;
        double q1 = 0.0;
        double q2 = 0.0;
        const int n = std::min(count, kFrameSamples);
        for (int i = 0; i < n; ++i) {
            const double x = (samples[i] / 32768.0) * m_hannWindow[i];
            q0 = coeff * q1 - q2 + x;
            q2 = q1;
            q1 = q0;
        }
        const double mag = std::sqrt(std::max(0.0, q1 * q1 + q2 * q2 - q1 * q2 * coeff)) / (count * 0.25);
        // Gentle high-frequency tilt so treble bars respond clearly
        const double gain = 2.6 + b * 0.75;
        const double target = std::clamp(std::pow(mag * gain, 0.72), 0.0, 1.0);
        const double alpha = (target > m_bands[b]) ? 0.55 : 0.24;
        const double next = m_bands[b] + alpha * (target - m_bands[b]);
        if (std::abs(next - m_bands[b]) > 0.008) {
            changed = true;
        }
        m_bands[b] = next;
        m_levels[b] = next;
    }

    if (changed) {
        Q_EMIT levelsChanged();
    }
}

void AudioMonitor::onDecayTick()
{
    if (m_hasSignal && (!m_lastSignalTimer.isValid() || m_lastSignalTimer.elapsed() > 750)) {
        m_hasSignal = false;
        Q_EMIT hasSignalChanged();
    }

    if (!m_active) {
        bool anyNonZero = false;
        for (int b = 0; b < 5; ++b) {
            m_bands[b] *= 0.72;
            if (m_bands[b] < 0.01) {
                m_bands[b] = 0.0;
            } else {
                anyNonZero = true;
            }
            m_levels[b] = m_bands[b];
        }
        Q_EMIT levelsChanged();
        if (!anyNonZero) {
            m_decayTimer->stop();
        }
    }
}
