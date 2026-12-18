#include "jobprogresscontroller.h"
#include "kwinfocushelper.h"

#include <QDBusConnection>
#include <QtGlobal>

JobProgressController::JobProgressController(QObject *parent)
    : QObject(parent)
{
    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.kde.kuiserver"),
        QStringLiteral("/org/kde/notificationmanager/jobs"),
        QStringLiteral("com.canonical.Unity.LauncherEntry"),
        QStringLiteral("Update"),
        this, SLOT(onLauncherUpdate(QString,QVariantMap)));
}

void JobProgressController::onLauncherUpdate(const QString &application,
                                             const QVariantMap &properties)
{
    const bool visible = properties.value(QStringLiteral("progress-visible"), false).toBool();
    const QString proxy = properties.value(QStringLiteral("proxied-for")).toString();
    const bool active = visible && (proxy.isEmpty() || proxy == QLatin1String("kuiserver"));

    if (active) {
        QString key = application;
        if (key.startsWith(QLatin1String("application://"))) {
            key = key.mid(QStringLiteral("application://").size());
        }
        key = key.trimmed();
        if (!key.isEmpty()) {
            m_applicationKey = key;
        }
    }

    int percent = 0;
    if (active) {
        const double progress = properties.value(QStringLiteral("progress"), 0.0).toDouble();
        percent = qBound(0, int(qRound(progress * 100.0)), 100);
    }

    if (m_active != active || m_percent != percent) {
        m_active = active;
        m_percent = percent;
        Q_EMIT stateChanged();
    }
}

void JobProgressController::focusFileManager()
{
    const QString key = m_applicationKey.isEmpty()
        ? QStringLiteral("dolphin")
        : m_applicationKey;
    KWinFocusHelper::focusWindowByKey(key, QStringLiteral("dynamic-island-focus-files"), true);
}
