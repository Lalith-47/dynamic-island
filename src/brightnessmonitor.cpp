#include "brightnessmonitor.h"

#include <QDBusConnection>
#include <QDBusPendingCall>
#include <QDBusMessage>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>
#include <QProcess>

BrightnessMonitor::BrightnessMonitor(QObject *parent)
    : QObject(parent)
{
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::fileChanged, this, &BrightnessMonitor::onBacklightFileChanged);

    discoverBacklight();

    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.kde.Solid.PowerManagement"),
        QStringLiteral("/org/kde/Solid/PowerManagement/Actions/BrightnessControl"),
        QStringLiteral("org.kde.Solid.PowerManagement.Actions.BrightnessControl"),
        QStringLiteral("brightnessChanged"),
        this,
        SLOT(onPowerDevilChanged(int)));
}

void BrightnessMonitor::discoverBacklight()
{
    QDir dir(QStringLiteral("/sys/class/backlight"));
    const QStringList entries = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        const QString base = dir.filePath(entry);
        QFile maxFile(base + QStringLiteral("/max_brightness"));
        QFile curFile(base + QStringLiteral("/brightness"));
        if (!maxFile.open(QIODevice::ReadOnly) || !curFile.open(QIODevice::ReadOnly)) {
            continue;
        }
        bool okMax = false;
        const int maxVal = QString::fromUtf8(maxFile.readAll()).trimmed().toInt(&okMax);
        bool okCur = false;
        const int curVal = QString::fromUtf8(curFile.readAll()).trimmed().toInt(&okCur);
        if (okMax && okCur && maxVal > 0) {
            m_maxBrightness = maxVal;
            m_brightnessFile = base + QStringLiteral("/brightness");
            m_watcher->addPath(m_brightnessFile);
            applyPercent(qRound(curVal * 100.0 / m_maxBrightness), false);
            m_initialized = true;
            return;
        }
    }
    m_initialized = true;
}

void BrightnessMonitor::onBacklightFileChanged()
{
    if (m_brightnessFile.isEmpty() || m_maxBrightness <= 0) {
        return;
    }
    if (!m_watcher->files().contains(m_brightnessFile)) {
        m_watcher->addPath(m_brightnessFile);
    }
    QFile curFile(m_brightnessFile);
    if (!curFile.open(QIODevice::ReadOnly)) {
        return;
    }
    bool ok = false;
    const int curVal = QString::fromUtf8(curFile.readAll()).trimmed().toInt(&ok);
    if (ok) {
        const bool userDriven = (QDateTime::currentMSecsSinceEpoch() - m_userSetAt) < 1500;
        applyPercent(qRound(curVal * 100.0 / m_maxBrightness), m_initialized && !userDriven);
    }
}

void BrightnessMonitor::setBrightness(int percent)
{
    percent = qBound(0, percent, 100);
    m_userSetAt = QDateTime::currentMSecsSinceEpoch();

    if (!QProcess::startDetached(QStringLiteral("brightnessctl"),
            {QStringLiteral("set"), QStringLiteral("%1%").arg(percent)})) {
        if (!m_brightnessFile.isEmpty() && m_maxBrightness > 0) {
            QFile file(m_brightnessFile);
            if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                file.write(QByteArray::number(qRound(percent * m_maxBrightness / 100.0)));
            }
        } else {
            QDBusMessage message = QDBusMessage::createMethodCall(
                QStringLiteral("org.kde.Solid.PowerManagement"),
                QStringLiteral("/org/kde/Solid/PowerManagement/Actions/BrightnessControl"),
                QStringLiteral("org.kde.Solid.PowerManagement.Actions.BrightnessControl"),
                QStringLiteral("setBrightnessSilent"));
            message << percent;
            QDBusConnection::sessionBus().asyncCall(message);
        }
    }

    applyPercent(percent, false);
}

void BrightnessMonitor::onPowerDevilChanged(int value)
{
    if (m_maxBrightness > 0) {
        const int percent = value <= 100 ? value : qRound(value * 100.0 / m_maxBrightness);
        const bool userDriven = (QDateTime::currentMSecsSinceEpoch() - m_userSetAt) < 1500;
        applyPercent(percent, m_initialized && !userDriven);
    }
}

void BrightnessMonitor::applyPercent(int percent, bool emitHud)
{
    percent = qBound(0, percent, 100);
    if (percent == m_brightness) {
        return;
    }
    m_brightness = percent;
    Q_EMIT brightnessChanged();
    if (emitHud) {
        const QString icon = percent < 45 ? QStringLiteral("brightness-low") : QStringLiteral("brightness-high");
        Q_EMIT brightnessHud(percent, icon);
    }
}
