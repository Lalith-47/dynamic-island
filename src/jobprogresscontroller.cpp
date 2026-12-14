#include "jobprogresscontroller.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QFile>
#include <QStandardPaths>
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
    Q_UNUSED(application);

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
    QString key = m_applicationKey.isEmpty()
        ? QStringLiteral("dolphin")
        : m_applicationKey;
    key.remove(QLatin1Char('"')).remove(QLatin1Char('\\'));

    const QString path = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/dynamic-island-focus-files.js");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    const QString js = QStringLiteral(
        "var key = \"%1\";"
        "var list = workspace.windowList();"
        "for (var i = 0; i < list.length; i++) {"
        "  var w = list[i];"
        "  var df = (w.desktopFileName || '').toLowerCase();"
        "  var rc = (w.resourceClass || '').toLowerCase();"
        "  var cap = (w.caption || '').toLowerCase();"
        "  if (df.indexOf(key) !== -1 || rc.indexOf(key) !== -1 || cap.indexOf(key) !== -1) {"
        "    if (w.minimized) w.minimized = false;"
        "    workspace.activeWindow = w;"
        "    break;"
        "  }"
        "}")
        .arg(key);
    file.write(js.toUtf8());
    file.close();

    const QString scriptName = QStringLiteral("dynamic-island-focus-files");
    QDBusInterface scripting(QStringLiteral("org.kde.KWin"),
                             QStringLiteral("/Scripting"),
                             QStringLiteral("org.kde.kwin.Scripting"));
    scripting.call(QStringLiteral("unloadScript"), scriptName);
    const QDBusReply<int> id = scripting.call(QStringLiteral("loadScript"), path, scriptName);
    if (!id.isValid() || id.value() < 0) {
        return;
    }
    QDBusInterface script(QStringLiteral("org.kde.KWin"),
                          QStringLiteral("/Scripting/Script%1").arg(id.value()),
                          QStringLiteral("org.kde.kwin.Script"));
    script.call(QStringLiteral("run"));
}
