#include "notificationcontroller.h"

#include <QDBusConnection>
#include <QDBusPendingCall>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QProcess>
#include <QVariantMap>

namespace {
const QString kService = QStringLiteral("org.freedesktop.Notifications");
const QString kPath = QStringLiteral("/org/freedesktop/Notifications");
const QString kInterface = QStringLiteral("org.freedesktop.Notifications");
} // namespace

NotificationController::NotificationController(QObject *parent)
    : QObject(parent)
{
    updateAvailable();

    auto *watcher = new QDBusServiceWatcher(
        kService, QDBusConnection::sessionBus(),
        QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &) {
                updateAvailable();
            });
}

NotificationController::~NotificationController()
{
    if (m_cookie != 0) {
        QDBusMessage message = QDBusMessage::createMethodCall(kService, kPath, kInterface,
                                                              QStringLiteral("UnInhibit"));
        message << m_cookie;
        QDBusConnection::sessionBus().call(message, QDBus::NoBlock);
    }
}

void NotificationController::updateAvailable()
{
    const bool available = QDBusConnection::sessionBus().interface()
        && QDBusConnection::sessionBus().interface()->isServiceRegistered(kService);
    if (available != m_available) {
        m_available = available;
        Q_EMIT availableChanged();
    }
}

void NotificationController::setDnd(bool enabled)
{
    if (!m_available || m_dnd == enabled) {
        return;
    }

    if (enabled) {
        QDBusMessage message = QDBusMessage::createMethodCall(kService, kPath, kInterface,
                                                              QStringLiteral("Inhibit"));
        message << QStringLiteral("Dynamic Island")
                << QStringLiteral("Do Not Disturb")
                << QVariantMap();
        const QDBusMessage reply = QDBusConnection::sessionBus().call(message);
        if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
            return;
        }
        m_cookie = reply.arguments().at(0).toUInt();
        if (m_cookie == 0) {
            return;
        }
        m_dnd = true;
        Q_EMIT dndChanged();
    } else {
        if (m_cookie != 0) {
            QDBusMessage message = QDBusMessage::createMethodCall(kService, kPath, kInterface,
                                                                  QStringLiteral("UnInhibit"));
            message << m_cookie;
            QDBusConnection::sessionBus().asyncCall(message);
            m_cookie = 0;
        }
        m_dnd = false;
        Q_EMIT dndChanged();
    }
}

void NotificationController::openSettings()
{
    QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_notifications")});
}
