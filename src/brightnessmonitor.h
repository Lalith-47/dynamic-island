#pragma once

#include <QObject>
#include <QString>

class QFileSystemWatcher;

/**
 * Watches sysfs backlight brightness (and PowerDevil D-Bus) to report
 * screen brightness percentage changes for the Dynamic Island HUD.
 */
class BrightnessMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int brightness READ brightness NOTIFY brightnessChanged)

public:
    explicit BrightnessMonitor(QObject *parent = nullptr);

    int brightness() const { return m_brightness; }

    Q_INVOKABLE void setBrightness(int percent);

Q_SIGNALS:
    void brightnessChanged();
    void brightnessHud(int percent, const QString &iconName);

private slots:
    void onBacklightFileChanged();
    void onPowerDevilChanged(int value);

private:
    void discoverBacklight();
    void applyPercent(int percent, bool emitHud);

    QString m_brightnessFile;
    int m_maxBrightness = 0;
    int m_brightness = -1;
    bool m_initialized = false;
    qint64 m_userSetAt = 0;
    QFileSystemWatcher *m_watcher = nullptr;
};
