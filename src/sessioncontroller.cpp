#include "sessioncontroller.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>

SessionController::SessionController(QObject *parent)
    : QObject(parent)
{
}

void SessionController::shutdown()
{
    invokeSessionAction(QStringLiteral("promptShutDown"), QStringLiteral("logoutAndShutdown"));
}

void SessionController::restart()
{
    invokeSessionAction(QStringLiteral("promptReboot"), QStringLiteral("logoutAndReboot"));
}

void SessionController::logout()
{
    invokeSessionAction(QStringLiteral("promptLogout"), QStringLiteral("logout"));
}

void SessionController::invokeSessionAction(const QString &promptMethod, const QString &fallbackMethod)
{
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.LogoutPrompt"),
        QStringLiteral("/LogoutPrompt"),
        QStringLiteral("org.kde.LogoutPrompt"),
        promptMethod);

    QDBusPendingCall call = QDBusConnection::sessionBus().asyncCall(msg);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, fallbackMethod](QDBusPendingCallWatcher *) {
        if (watcher->isError()) {
            QDBusMessage fallback = QDBusMessage::createMethodCall(
                QStringLiteral("org.kde.Shutdown"),
                QStringLiteral("/Shutdown"),
                QStringLiteral("org.kde.Shutdown"),
                fallbackMethod);
            QDBusConnection::sessionBus().asyncCall(fallback);
        }
        watcher->deleteLater();
    });
}
