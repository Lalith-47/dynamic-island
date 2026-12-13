#include "brightnessmonitor.h"

#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>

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
        applyPercent(qRound(curVal * 100.0 / m_maxBrightness), m_initialized);
    }
}

void BrightnessMonitor::onPowerDevilChanged(int value)
{
    if (m_maxBrightness > 0) {
        const int percent = value <= 100 ? value : qRound(value * 100.0 / m_maxBrightness);
        applyPercent(percent, m_initialized);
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
