#include "sessioncontroller.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QProcess>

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
    auto bus = QDBusConnection::sessionBus();

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.LogoutPrompt"),
        QStringLiteral("/LogoutPrompt"),
        QStringLiteral("org.kde.LogoutPrompt"),
        promptMethod);

    QDBusPendingCall call = bus.asyncCall(msg);
    auto *watcher = new QDBusPendingCallWatcher(call, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, fallbackMethod](QDBusPendingCallWatcher *) {
        if (watcher->isError()) {
            QDBusMessage fallback = QDBusMessage::createMethodCall(
                QStringLiteral("org.kde.Shutdown"),
                QStringLiteral("/Shutdown"),
                QStringLiteral("org.kde.Shutdown"),
                fallbackMethod);
            QDBusPendingCall fbCall = QDBusConnection::sessionBus().asyncCall(fallback);
            auto *fbWatcher = new QDBusPendingCallWatcher(fbCall, this);
            connect(fbWatcher, &QDBusPendingCallWatcher::finished, this, [fbWatcher, fallbackMethod](QDBusPendingCallWatcher *) {
                if (fbWatcher->isError()) {
                    if (fallbackMethod == QLatin1String("logoutAndShutdown")) {
                        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("poweroff")});
                    } else if (fallbackMethod == QLatin1String("logoutAndReboot")) {
                        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("reboot")});
                    } else {
                        const QString sid = qEnvironmentVariable("XDG_SESSION_ID");
                        if (!sid.isEmpty()) {
                            QProcess::startDetached(QStringLiteral("loginctl"), {QStringLiteral("terminate-session"), sid});
                        }
                    }
                }
                fbWatcher->deleteLater();
            });
        }
        watcher->deleteLater();
    });
}
