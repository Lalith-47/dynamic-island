#include <QDBusInterface>
#include <QDBusReply>
#include <QDebug>
#include <QFile>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QTimer>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QDateTime>
#include <QtQml/qqml.h>

#include "audiomonitor.h"
#include "brightnessmonitor.h"
#include "islandconfig.h"
#include "islandscreen.h"
#include "mpriscontroller.h"
#include "sessioncontroller.h"
#include "systemmonitor.h"
#include "volumemonitor.h"
#include "wallpapercolor.h"

// KWin 6.8 has no client API to opt out of screen capture, so ask KWin's
// scripting engine to mark our window as excluded.
static void ensureCaptureExcluded()
{
    const QString path = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/dynamic-island-exclude.js");

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    file.write(R"JS(
var list = workspace.windowList();
for (var i = 0; i < list.length; i++) {
    if (list[i].resourceClass === "dynamic-island") {
        list[i].excludeFromCapture = true;
    }
}
workspace.windowAdded.connect(function (w) {
    if (w && w.resourceClass === "dynamic-island") {
        w.excludeFromCapture = true;
    }
});
)JS");
    file.close();

    QDBusInterface scripting(QStringLiteral("org.kde.KWin"),
                             QStringLiteral("/Scripting"),
                             QStringLiteral("org.kde.kwin.Scripting"));
    const QDBusReply<int> id = scripting.call(QStringLiteral("loadScript"), path,
        QStringLiteral("dynamic-island-exclude-%1").arg(QDateTime::currentMSecsSinceEpoch()));
    if (!id.isValid()) {
        return;
    }
    QDBusInterface script(QStringLiteral("org.kde.KWin"),
                          QStringLiteral("/Scripting/Script%1").arg(id.value()),
                          QStringLiteral("org.kde.kwin.Script"));
    script.call(QStringLiteral("run"));
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("dynamic-island"));
    app.setApplicationDisplayName(QStringLiteral("Dynamic Island"));
    app.setDesktopFileName(QStringLiteral("dynamic-island"));
    app.setOrganizationName(QStringLiteral("opencode"));
    app.setQuitOnLastWindowClosed(true);

    qmlRegisterType<AudioMonitor>("org.kde.dynamicisland", 1, 0, "AudioMonitor");
    qmlRegisterType<BrightnessMonitor>("org.kde.dynamicisland", 1, 0, "BrightnessMonitor");
    qmlRegisterType<MprisController>("org.kde.dynamicisland", 1, 0, "MprisController");
    qmlRegisterType<SessionController>("org.kde.dynamicisland", 1, 0, "SessionController");
    qmlRegisterType<SystemMonitor>("org.kde.dynamicisland", 1, 0, "SystemMonitor");
    qmlRegisterType<VolumeMonitor>("org.kde.dynamicisland", 1, 0, "VolumeMonitor");
    qmlRegisterType<IslandScreen>("org.kde.dynamicisland", 1, 0, "IslandScreen");
    qmlRegisterType<IslandConfig>("org.kde.dynamicisland", 1, 0, "IslandConfig");
    qmlRegisterType<WallpaperColor>("org.kde.dynamicisland", 1, 0, "WallpaperColor");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("hoverToOpen"),
        !qEnvironmentVariableIsSet("DYNAMIC_ISLAND_NO_HOVER"));

    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
                     [](const QList<QQmlError> &warnings) {
        for (const QQmlError &warning : warnings) {
            qWarning() << "QML warning:" << warning.toString();
        }
    });

    QQmlComponent component(&engine, QUrl(QStringLiteral("qrc:/qml/Island.qml")));
    for (const QQmlError &error : component.errors()) {
        qWarning() << "QML error:" << error.toString();
    }

    QObject *root = component.create();
    if (!root) {
        return 1;
    }

    // Apply the capture exclusion once the window is mapped.
    QTimer::singleShot(700, &app, &ensureCaptureExcluded);

    // Testing aid: DYNAMIC_ISLAND_EXPANDED=1 starts with the island open.
    if (qEnvironmentVariableIsSet("DYNAMIC_ISLAND_EXPANDED")) {
        root->setProperty("expanded", true);
    }

    return app.exec();
}
