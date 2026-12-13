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

    m_applyTimer = new QTimer(this);
    m_applyTimer->setSingleShot(true);
    m_applyTimer->setInterval(25);
    connect(m_applyTimer, &QTimer::timeout, this, &VolumeMonitor::applyPendingVolume);

    m_deviceTimer = new QTimer(this);
    m_deviceTimer->setInterval(6000);
    connect(m_deviceTimer, &QTimer::timeout, this, &VolumeMonitor::refreshDeviceName);
    m_deviceTimer->start();
    refreshDeviceName();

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
    if (m_applyTimer->isActive()) {
        return;
    }
    auto *proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        proc->deleteLater();
        if (m_applyTimer->isActive()) {
            return;
        }
        if (status == QProcess::NormalExit && exitCode == 0) {
            const QString output = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
            static const QRegularExpression regex(QStringLiteral("Volume:\\s*([0-9.]+)"));
            const QRegularExpressionMatch match = regex.match(output);
            if (match.hasMatch()) {
                const int percent = qRound(match.captured(1).toDouble() * 100.0);
                update(percent, output.contains(QStringLiteral("[MUTED]"), Qt::CaseInsensitive));
                return;
            }
        }
        QString output;
        if (runPactl({QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@")}, &output)) {
            static const QRegularExpression regex(QStringLiteral("(\\d+)%"));
            const QRegularExpressionMatch match = regex.match(output);
            const int percent = match.hasMatch() ? match.captured(1).toInt() : 0;
            QString muteOutput;
            const bool muted = runPactl({QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@")}, &muteOutput)
                && muteOutput.contains(QStringLiteral("yes"));
            update(percent, muted);
        }
    });
    proc->start(QStringLiteral("wpctl"), {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")});
}

void VolumeMonitor::update(int volume, bool muted)
{
    volume = qBound(0, volume, 150);
    const bool changed = (volume != m_volume) || (muted != m_muted);
    if (volume != m_volume) {
        m_volume = volume;
        Q_EMIT volumeChanged();
    }
    if (muted != m_muted) {
        m_muted = muted;
        Q_EMIT mutedChanged();
    }
    if (m_initialized && changed) {
        Q_EMIT volumeHud(m_volume, m_muted, iconName());
    }
    m_initialized = true;
}

void VolumeMonitor::setVolume(int percent)
{
    percent = qBound(0, percent, 100);
    m_pendingVolume = percent;
    m_applyTimer->start();
    m_timer->start();
    update(percent, m_muted);
}

void VolumeMonitor::applyPendingVolume()
{
    if (m_pendingVolume < 0) {
        return;
    }
    const int target = m_pendingVolume;
    m_pendingVolume = -1;
    if (!QProcess::startDetached(QStringLiteral("wpctl"),
            {QStringLiteral("set-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), QStringLiteral("%1%").arg(target)})) {
        QProcess::startDetached(QStringLiteral("pactl"),
            {QStringLiteral("set-sink-volume"), QStringLiteral("@DEFAULT_SINK@"), QStringLiteral("%1%").arg(target)});
    }
}

void VolumeMonitor::toggleMute()
{
    if (!QProcess::startDetached(QStringLiteral("wpctl"),
            {QStringLiteral("set-mute"), QStringLiteral("@DEFAULT_AUDIO_SINK@"), QStringLiteral("toggle")})) {
        QProcess::startDetached(QStringLiteral("pactl"),
            {QStringLiteral("set-sink-mute"), QStringLiteral("@DEFAULT_SINK@"), QStringLiteral("toggle")});
    }
    QTimer::singleShot(60, this, &VolumeMonitor::refresh);
}

void VolumeMonitor::refreshDeviceName()
{
    auto *proc = new QProcess(this);
    connect(proc, &QProcess::finished, this, [this, proc](int exitCode, QProcess::ExitStatus status) {
        proc->deleteLater();
        if (status != QProcess::NormalExit || exitCode != 0) {
            return;
        }
        const QString output = QString::fromUtf8(proc->readAllStandardOutput());
        static const QRegularExpression descriptionRegex(
            QStringLiteral("node\\.description = \"([^\"]*)\""));
        static const QRegularExpression nickRegex(
            QStringLiteral("node\\.nick = \"([^\"]*)\""));
        QString name;
        const QRegularExpressionMatch descriptionMatch = descriptionRegex.match(output);
        if (descriptionMatch.hasMatch()) {
            name = descriptionMatch.captured(1).trimmed();
        } else {
            const QRegularExpressionMatch nickMatch = nickRegex.match(output);
            if (nickMatch.hasMatch()) {
                name = nickMatch.captured(1).trimmed();
            }
        }
        if (!name.isEmpty() && name != m_deviceName) {
            m_deviceName = name;
            Q_EMIT deviceNameChanged();
        }
    });
    proc->start(QStringLiteral("wpctl"),
                {QStringLiteral("inspect"), QStringLiteral("@DEFAULT_AUDIO_SINK@")});
}

void VolumeMonitor::openSettings()
{
    QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_pulseaudio")});
}
