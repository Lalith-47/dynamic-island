#include "compatcheck.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDebug>
#include <QStandardPaths>
#include <QtGlobal>

namespace {

bool isServicePresent(const QDBusConnection &bus, const QString &service)
{
    auto *iface = bus.interface();
    if (!iface) {
        return false;
    }
    if (iface->isServiceRegistered(service)) {
        return true;
    }
    const auto activatable = iface->activatableServiceNames();
    return activatable.isValid() && activatable.value().contains(service);
}

bool hasTool(const QString &name)
{
    return !QStandardPaths::findExecutable(name).isEmpty();
}

} // namespace

CompatCheck::CompatCheck(QObject *parent)
    : QObject(parent)
{
    runChecks();
}

void CompatCheck::runChecks()
{
    m_qtVersion = QString::fromLatin1(qVersion());
    m_sessionType = qEnvironmentVariable("XDG_SESSION_TYPE", QStringLiteral("unknown"));
    m_desktopEnv = qEnvironmentVariable("XDG_CURRENT_DESKTOP", QStringLiteral("unknown"));
    m_plasmaVersion = qEnvironmentVariable("KDE_SESSION_VERSION", QStringLiteral("unknown"));

    const QDBusConnection sessionBus = QDBusConnection::sessionBus();
    const QDBusConnection systemBus = QDBusConnection::systemBus();

    const QList<QPair<QString, bool>> services = {
        {QStringLiteral("org.freedesktop.Notifications"),
         isServicePresent(sessionBus, QStringLiteral("org.freedesktop.Notifications"))},
        {QStringLiteral("org.freedesktop.UPower"),
         isServicePresent(systemBus, QStringLiteral("org.freedesktop.UPower"))},
        {QStringLiteral("org.bluez"),
         isServicePresent(systemBus, QStringLiteral("org.bluez"))},
        {QStringLiteral("org.freedesktop.NetworkManager"),
         isServicePresent(systemBus, QStringLiteral("org.freedesktop.NetworkManager"))},
        {QStringLiteral("org.kde.Solid.PowerManagement"),
         isServicePresent(sessionBus, QStringLiteral("org.kde.Solid.PowerManagement"))},
        {QStringLiteral("org.kde.StatusNotifierWatcher"),
         isServicePresent(sessionBus, QStringLiteral("org.kde.StatusNotifierWatcher"))},
    };

    for (const auto &entry : services) {
        if (entry.second) {
            m_availableServices.append(entry.first);
        } else {
            m_missingServices.append(entry.first);
        }
    }

    const QStringList tools = {
        QStringLiteral("pipewire"),
        QStringLiteral("wpctl"),
        QStringLiteral("pactl"),
        QStringLiteral("tlp"),
        QStringLiteral("powerprofilesctl"),
        QStringLiteral("brightnessctl"),
        QStringLiteral("nmcli"),
        QStringLiteral("bluetoothctl"),
    };

    for (const QString &tool : tools) {
        if (hasTool(tool)) {
            m_availableTools.append(tool);
        } else {
            m_missingDependencies.append(tool);
        }
    }

    m_hasPipeWire = m_availableTools.contains(QStringLiteral("pipewire"))
        || m_availableTools.contains(QStringLiteral("wpctl"))
        || m_availableTools.contains(QStringLiteral("pactl"));
    m_hasTlp = m_availableTools.contains(QStringLiteral("tlp"));
    m_hasPowerProfilesDaemon = m_availableTools.contains(QStringLiteral("powerprofilesctl"))
        || isServicePresent(systemBus, QStringLiteral("net.hadess.PowerProfiles"))
        || isServicePresent(systemBus, QStringLiteral("org.freedesktop.UPower.PowerProfiles"));
}

void CompatCheck::logSummary() const
{
    qInfo().noquote()
        << QStringLiteral("DynamicIsland CompatCheck: Qt=%1 Desktop=%2 KDE=%3 Session=%4")
               .arg(m_qtVersion, m_desktopEnv, m_plasmaVersion, m_sessionType);
    qInfo().noquote()
        << QStringLiteral("DynamicIsland D-Bus available: %1")
               .arg(m_availableServices.join(QStringLiteral(", ")));
    if (!m_missingServices.isEmpty()) {
        qInfo().noquote()
            << QStringLiteral("DynamicIsland D-Bus missing: %1")
                   .arg(m_missingServices.join(QStringLiteral(", ")));
    }
    qInfo().noquote()
        << QStringLiteral("DynamicIsland tools available: %1 | PipeWire=%2 TLP=%3 PPD=%4")
               .arg(m_availableTools.join(QStringLiteral(", ")),
                    m_hasPipeWire ? QStringLiteral("yes") : QStringLiteral("no"),
                    m_hasTlp ? QStringLiteral("yes") : QStringLiteral("no"),
                    m_hasPowerProfilesDaemon ? QStringLiteral("yes") : QStringLiteral("no"));
    if (!m_missingDependencies.isEmpty()) {
        qInfo().noquote()
            << QStringLiteral("DynamicIsland optional tools not on PATH: %1")
                   .arg(m_missingDependencies.join(QStringLiteral(", ")));
    }
}
