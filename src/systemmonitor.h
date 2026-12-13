#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

class QDBusMessage;

/**
 * Listens for UPower (charger plug/unplug, low battery) and BlueZ
 * (Bluetooth connect/disconnect + battery %) events on the system D-Bus,
 * plus sends desktop notifications for timer completion.
 */
class SystemMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)

public:
    explicit SystemMonitor(QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    Q_INVOKABLE void sendNotification(const QString &title, const QString &body);

Q_SIGNALS:
    void enabledChanged();
    void alertTriggered(const QString &iconName, const QString &text, const QString &accentHex);

private slots:
    void onUPowerPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);
    void onBluezPropertiesChanged(const QDBusMessage &message);

private:
    void readInitialUPower();

    bool m_enabled = true;
    bool m_upowerInitialized = false;
    bool m_onBattery = false;
    int m_batteryPercent = 100;
    int m_lastLowWarnLevel = 100;
};
