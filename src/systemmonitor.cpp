#include "systemmonitor.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusReply>
#include <QDBusVariant>

SystemMonitor::SystemMonitor(QObject *parent)
    : QObject(parent)
{
    auto sys = QDBusConnection::systemBus();

    sys.connect(QStringLiteral("org.freedesktop.UPower"),
                QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"),
                this,
                SLOT(onUPowerPropertiesChanged(QString, QVariantMap, QStringList)));

    sys.connect(QStringLiteral("org.bluez"),
                QString(),
                QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("PropertiesChanged"),
                this,
                SLOT(onBluezPropertiesChanged(QDBusMessage)));

    readInitialUPower();
}

void SystemMonitor::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    Q_EMIT enabledChanged();
}

void SystemMonitor::readInitialUPower()
{
    QDBusInterface upower(QStringLiteral("org.freedesktop.UPower"),
                          QStringLiteral("/org/freedesktop/UPower"),
                          QStringLiteral("org.freedesktop.DBus.Properties"),
                          QDBusConnection::systemBus());
    const QDBusReply<QVariant> onBat = upower.call(
        QStringLiteral("Get"), QStringLiteral("org.freedesktop.UPower"), QStringLiteral("OnBattery"));
    if (onBat.isValid()) {
        m_onBattery = onBat.value().toBool();
    }

    QDBusInterface dev(QStringLiteral("org.freedesktop.UPower"),
                       QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                       QStringLiteral("org.freedesktop.DBus.Properties"),
                       QDBusConnection::systemBus());
    const QDBusReply<QVariant> pct = dev.call(
        QStringLiteral("Get"), QStringLiteral("org.freedesktop.UPower.Device"), QStringLiteral("Percentage"));
    if (pct.isValid()) {
        m_batteryPercent = qRound(pct.value().toDouble());
    }
    m_upowerInitialized = true;
}

void SystemMonitor::onUPowerPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &)
{
    if (interface != QLatin1String("org.freedesktop.UPower.Device")) {
        return;
    }

    if (changed.contains(QStringLiteral("Percentage"))) {
        m_batteryPercent = qRound(changed.value(QStringLiteral("Percentage")).toDouble());
    }

    if (changed.contains(QStringLiteral("State"))) {
        // UPower Device State: 1 = Charging, 2 = Discharging, 4 = Fully charged
        const uint state = changed.value(QStringLiteral("State")).toUInt();
        const bool nowOnBattery = (state == 2);
        if (m_upowerInitialized && nowOnBattery != m_onBattery) {
            m_onBattery = nowOnBattery;
            if (!m_onBattery) {
                m_lastLowWarnLevel = 100;
                if (m_enabled) {
                    Q_EMIT alertTriggered(
                        QStringLiteral("battery-good-charging"),
                        QStringLiteral("Charging · %1%").arg(m_batteryPercent),
                        QStringLiteral("#4ade80"));
                }
            } else if (m_enabled) {
                Q_EMIT alertTriggered(
                    QStringLiteral("battery-good"),
                    QStringLiteral("On Battery · %1%").arg(m_batteryPercent),
                    QStringLiteral("#facc15"));
            }
        }
    }

    if (m_enabled && m_onBattery && m_batteryPercent > 0) {
        if (m_batteryPercent <= 10 && m_lastLowWarnLevel > 10) {
            m_lastLowWarnLevel = 10;
            Q_EMIT alertTriggered(
                QStringLiteral("battery-caution"),
                QStringLiteral("Battery Low · %1%").arg(m_batteryPercent),
                QStringLiteral("#ef4444"));
        } else if (m_batteryPercent <= 20 && m_lastLowWarnLevel > 20) {
            m_lastLowWarnLevel = 20;
            Q_EMIT alertTriggered(
                QStringLiteral("battery-low"),
                QStringLiteral("Battery · %1%").arg(m_batteryPercent),
                QStringLiteral("#f59e0b"));
        }
    }
}

void SystemMonitor::onBluezPropertiesChanged(const QDBusMessage &message)
{
    if (!m_enabled) {
        return;
    }
    const QList<QVariant> args = message.arguments();
    if (args.size() < 2) {
        return;
    }
    const QString interface = args.at(0).toString();
    if (interface != QLatin1String("org.bluez.Device1")) {
        return;
    }
    const QVariantMap changed = qdbus_cast<QVariantMap>(args.at(1));
    if (!changed.contains(QStringLiteral("Connected"))) {
        return;
    }

    const bool connected = changed.value(QStringLiteral("Connected")).toBool();
    const QString objPath = message.path();

    QDBusInterface props(QStringLiteral("org.bluez"),
                           objPath,
                           QStringLiteral("org.freedesktop.DBus.Properties"),
                           QDBusConnection::systemBus());
    const QDBusReply<QVariant> aliasReply = props.call(
        QStringLiteral("Get"), QStringLiteral("org.bluez.Device1"), QStringLiteral("Alias"));
    QString name = aliasReply.isValid() ? aliasReply.value().toString().trimmed() : QStringLiteral("Bluetooth");
    if (name.size() > 16) {
        name = name.left(15) + QStringLiteral("…");
    }

    if (connected) {
        const QDBusReply<QVariant> batReply = props.call(
            QStringLiteral("Get"), QStringLiteral("org.bluez.Battery1"), QStringLiteral("Percentage"));
        const QString text = batReply.isValid()
            ? QStringLiteral("%1 · %2%").arg(name).arg(batReply.value().toInt())
            : QStringLiteral("%1 Connected").arg(name);
        Q_EMIT alertTriggered(
            QStringLiteral("network-bluetooth-activated-symbolic"),
            text,
            QStringLiteral("#60a5fa"));
    } else {
        Q_EMIT alertTriggered(
            QStringLiteral("network-bluetooth-inactive-symbolic"),
            QStringLiteral("%1 Off").arg(name),
            QStringLiteral("#94a3b8"));
    }
}

void SystemMonitor::sendNotification(const QString &title, const QString &body)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("Notify"));
    msg << QStringLiteral("Dynamic Island")
        << quint32(0)
        << QStringLiteral("chronometer")
        << title
        << body
        << QStringList()
        << QVariantMap()
        << int(5000);
    QDBusConnection::sessionBus().asyncCall(msg);
}
