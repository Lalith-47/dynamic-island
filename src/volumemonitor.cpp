#include "volumemonitor.h"

#include <QProcess>
#include <QRegularExpression>
#include <QTimer>

#include <cmath>

VolumeMonitor::VolumeMonitor(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(700);
    connect(m_timer, &QTimer::timeout, this, &VolumeMonitor::refresh);
    m_timer->start();

    refresh();
}

QString VolumeMonitor::iconName() const
{
    if (m_muted || m_volume == 0) {
        return QStringLiteral("audio-volume-muted");
    }
    if (m_volume < 34) {
        return QStringLiteral("audio-volume-low");
    }
    if (m_volume < 67) {
        return QStringLiteral("audio-volume-medium");
    }
    return QStringLiteral("audio-volume-high");
}

bool VolumeMonitor::runWpctl(const QStringList &arguments, QString *output) const
{
    QProcess process;
    process.start(QStringLiteral("wpctl"), arguments);
    if (!process.waitForFinished(1500) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return false;
    }
    if (output) {
        *output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    }
    return true;
}

bool VolumeMonitor::runPactl(const QStringList &arguments, QString *output) const
{
    QProcess process;
    process.start(QStringLiteral("pactl"), arguments);
    if (!process.waitForFinished(1500) || process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return false;
    }
    if (output) {
        *output = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    }
    return true;
}

void VolumeMonitor::refresh()
{
    QString output;
    if (runWpctl({QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")}, &output)) {
        // Volume: 0.80  [MUTED]
        static const QRegularExpression regex(QStringLiteral("Volume:\\s*([0-9.]+)"));
        const QRegularExpressionMatch match = regex.match(output);
        if (match.hasMatch()) {
            const int percent = qRound(match.captured(1).toDouble() * 100.0);
            update(percent, output.contains(QStringLiteral("[MUTED]"), Qt::CaseInsensitive));
            return;
        }
    }

    if (runPactl({QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@")}, &output)) {
        static const QRegularExpression regex(QStringLiteral("(\\d+)%"));
        const QRegularExpressionMatch match = regex.match(output);
        const int percent = match.hasMatch() ? match.captured(1).toInt() : 0;
        QString muteOutput;
        const bool muted = runPactl({QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@")}, &muteOutput)
            && muteOutput.contains(QStringLiteral("yes"));
        update(percent, muted);
    }
}

void VolumeMonitor::update(int volume, bool muted)
{
    volume = qBound(0, volume, 150);
    if (volume != m_volume) {
        m_volume = volume;
        Q_EMIT volumeChanged();
    }
    if (muted != m_muted) {
        m_muted = muted;
        Q_EMIT mutedChanged();
    }
}

void VolumeMonitor::setVolume(int percent)
{
    percent = qBound(0, percent, 150);
    QString output;
    if (!runWpctl({QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), QStringLiteral("%1%").arg(percent)}, &output)) {
        runPactl({QStringLiteral("set-sink-volume"), QStringLiteral("@DEFAULT_SINK@"), QStringLiteral("%1%").arg(percent)}, &output);
    }
    update(percent, m_muted);
}

void VolumeMonitor::toggleMute()
{
    QString output;
    if (!runWpctl({QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), QStringLiteral("toggle")}, &output)) {
        runPactl({QStringLiteral("set-sink-mute"), QStringLiteral("@DEFAULT_SINK@"), QStringLiteral("toggle")}, &output);
    }
    refresh();
}
