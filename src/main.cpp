#include <functional>
#include <memory>

#include <KWindowEffects>

#include <QDebug>
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QQuickWindow>
#include <QWindow>
#include <QTimer>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlError>
#include <QtQml/qqml.h>

#include "audiocontroller.h"
#include "audiomonitor.h"
#include "bluetoothcontroller.h"
#include "brightnessmonitor.h"
#include "calendarcontroller.h"
#include "clipboardcontroller.h"
#include "compatcheck.h"
#include "filetraycontroller.h"
#include "fullscreencontroller.h"
#include "hardwaremonitor.h"
#include "hotkeycontroller.h"
#include "islandconfig.h"
#include "islandscreen.h"
#include "jobprogresscontroller.h"
#include "liveactivitycontroller.h"
#include "lyricscontroller.h"
#include "mpriscontroller.h"
#include "networkcontroller.h"
#include "notificationcontroller.h"
#include "powercontroller.h"
#include "privacymonitor.h"
#include "quicklookupcontroller.h"
#include "serviceactivitymonitor.h"
#include "sessioncontroller.h"
#include "springengine.h"
#include "statusnotifiercontroller.h"
#include "systemmonitor.h"
#include "volumemonitor.h"
#include "wallpapercolor.h"
#include "weathercontroller.h"
#include "wisprflowmonitor.h"

namespace {
[[maybe_unused]] void applyWindowBlur(QWindow *window, bool enabled)
{
    if (window) {
        KWindowEffects::enableBlurBehind(window, enabled);
    }
}
} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("dynamic-island"));
    app.setApplicationDisplayName(QStringLiteral("Dynamic Island"));
    app.setDesktopFileName(QStringLiteral("dynamic-island"));
    app.setOrganizationName(QStringLiteral("dynamic-island"));
    app.setQuitOnLastWindowClosed(true);

    const QStringList args = app.arguments();
    if (args.contains(QStringLiteral("--anim-lab"))) {
        qmlRegisterType<SpringEngine>("org.kde.dynamicisland", 1, 0, "SpringEngine");
        QQmlApplicationEngine labEngine;
        QQmlComponent labComp(&labEngine, QUrl(QStringLiteral("qrc:/qml/AnimLabWindow.qml")));
        if (labComp.isError()) {
            for (const QQmlError &e : labComp.errors()) {
                qWarning() << "AnimLab QML error:" << e.toString();
            }
            return 1;
        }
        if (!labComp.create()) {
            return 1;
        }
        return app.exec();
    }

    const int demoIdx = args.indexOf(QStringLiteral("--demo"));
    const bool demoAll = args.contains(QStringLiteral("--demo-all"));
    if (demoAll || (demoIdx >= 0 && demoIdx + 1 < args.size())) {
        QStringList demoStates;
        if (demoAll) {
            demoStates = {QStringLiteral("idle"), QStringLiteral("camera"), QStringLiteral("mic"),
                          QStringLiteral("media"), QStringLiteral("calendar"), QStringLiteral("weather"),
                          QStringLiteral("hardware"), QStringLiteral("gamebar")};
        } else {
            demoStates = {args.at(demoIdx + 1)};
        }

        const QString outDir = QDir::currentPath() + QStringLiteral("/parity/renders");
        QDir().mkpath(outDir);

        QQmlApplicationEngine demoEngine;
        QQmlComponent demoComp(&demoEngine, QUrl(QStringLiteral("qrc:/qml/DemoHarness.qml")));
        if (demoComp.isError()) {
            for (const QQmlError &e : demoComp.errors()) {
                qWarning() << "Demo QML error:" << e.toString();
            }
            return 1;
        }
        auto *win = qobject_cast<QQuickWindow *>(demoComp.create());
        if (!win) {
            return 1;
        }

        auto renderNext = std::make_shared<std::function<void(int)>>();
        *renderNext = [win, demoStates, outDir, renderNext](int idx) {
            if (idx >= demoStates.size()) {
                QCoreApplication::quit();
                return;
            }
            const QString st = demoStates.at(idx);
            win->setProperty("demoState", st);
            win->update();
            QTimer::singleShot(180, win, [win, st, outDir, idx, renderNext]() {
                const QImage img = win->grabWindow();
                if (!img.isNull()) {
                    img.save(outDir + QLatin1Char('/') + st + QStringLiteral(".png"));
                }
                (*renderNext)(idx + 1);
            });
        };
        QTimer::singleShot(250, win, [renderNext]() { (*renderNext)(0); });
        return app.exec();
    }

    CompatCheck compat;
    compat.logSummary();

    qmlRegisterSingletonInstance("org.kde.dynamicisland", 1, 0, "CompatCheck", &compat);
    qmlRegisterSingletonType(QUrl(QStringLiteral("qrc:/qml/Theme.qml")),
                             "org.kde.dynamicisland", 1, 0, "Theme");

    qmlRegisterType<AudioController>("org.kde.dynamicisland", 1, 0, "AudioController");
    qmlRegisterType<AudioMonitor>("org.kde.dynamicisland", 1, 0, "AudioMonitor");
    qmlRegisterType<BluetoothController>("org.kde.dynamicisland", 1, 0, "BluetoothController");
    qmlRegisterType<BrightnessMonitor>("org.kde.dynamicisland", 1, 0, "BrightnessMonitor");
    qmlRegisterType<CalendarController>("org.kde.dynamicisland", 1, 0, "CalendarController");
    qmlRegisterType<ClipboardController>("org.kde.dynamicisland", 1, 0, "ClipboardController");
    qmlRegisterType<FileTrayController>("org.kde.dynamicisland", 1, 0, "FileTrayController");
    qmlRegisterType<FullscreenController>("org.kde.dynamicisland", 1, 0, "FullscreenController");
    qmlRegisterType<HardwareMonitor>("org.kde.dynamicisland", 1, 0, "HardwareMonitor");
    qmlRegisterType<HotkeyController>("org.kde.dynamicisland", 1, 0, "HotkeyController");
    qmlRegisterType<JobProgressController>("org.kde.dynamicisland", 1, 0, "JobProgressController");
    qmlRegisterType<LiveActivityController>("org.kde.dynamicisland", 1, 0, "LiveActivityController");
    qmlRegisterType<LyricsController>("org.kde.dynamicisland", 1, 0, "LyricsController");
    qmlRegisterType<MprisController>("org.kde.dynamicisland", 1, 0, "MprisController");
    qmlRegisterType<NetworkController>("org.kde.dynamicisland", 1, 0, "NetworkController");
    qmlRegisterType<NotificationController>("org.kde.dynamicisland", 1, 0, "NotificationController");
    qmlRegisterType<PowerController>("org.kde.dynamicisland", 1, 0, "PowerController");
    qmlRegisterType<PrivacyMonitor>("org.kde.dynamicisland", 1, 0, "PrivacyMonitor");
    qmlRegisterType<QuickLookupController>("org.kde.dynamicisland", 1, 0, "QuickLookupController");
    qmlRegisterType<ServiceActivityMonitor>("org.kde.dynamicisland", 1, 0, "ServiceActivityMonitor");
    qmlRegisterType<SessionController>("org.kde.dynamicisland", 1, 0, "SessionController");
    qmlRegisterType<SpringEngine>("org.kde.dynamicisland", 1, 0, "SpringEngine");
    qmlRegisterType<StatusNotifierController>("org.kde.dynamicisland", 1, 0, "StatusNotifierController");
    qmlRegisterType<SystemMonitor>("org.kde.dynamicisland", 1, 0, "SystemMonitor");
    qmlRegisterType<VolumeMonitor>("org.kde.dynamicisland", 1, 0, "VolumeMonitor");
    qmlRegisterType<WeatherController>("org.kde.dynamicisland", 1, 0, "WeatherController");
    qmlRegisterType<WisprFlowMonitor>("org.kde.dynamicisland", 1, 0, "WisprFlowMonitor");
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

    // Testing aid: DYNAMIC_ISLAND_EXPANDED=1 starts with the island open.
    if (qEnvironmentVariableIsSet("DYNAMIC_ISLAND_EXPANDED")) {
        root->setProperty("expanded", true);
    }

    // Testing aid: DYNAMIC_ISLAND_SCREENSHOT=/path/out.png grabs the island
    // surface itself (it is excluded from desktop screenshots). PAGE selects
    // 0 media / 1 timer / 2 settings / 3 tray, TRAY_TAB picks the tray section.
    const QString screenshotPath = qEnvironmentVariable("DYNAMIC_ISLAND_SCREENSHOT");
    if (!screenshotPath.isEmpty()) {
        const int page = qEnvironmentVariableIntValue("DYNAMIC_ISLAND_PAGE");
        const int settingsTab = qEnvironmentVariableIntValue("DYNAMIC_ISLAND_SETTINGS_TAB");
        const int traySection = qEnvironmentVariableIntValue("DYNAMIC_ISLAND_TRAY_SECTION") - 1;
        const QString screenshotTarget = qEnvironmentVariable("DYNAMIC_ISLAND_SCREENSHOT_TARGET");
        const bool hasTrayDirection =
            qEnvironmentVariableIsSet("DYNAMIC_ISLAND_TRAY_DIRECTION");
        const int trayDirection = qEnvironmentVariableIntValue("DYNAMIC_ISLAND_TRAY_DIRECTION");
        root->setProperty("expanded", true);
        QTimer::singleShot(1400, &app, [root, page, settingsTab, traySection]() {
            root->setProperty("traySection", traySection);
            if (auto *window = qobject_cast<QQuickWindow *>(root)) {
                if (QObject *view = window->findChild<QObject *>(QStringLiteral("expandedView"))) {
                    view->setProperty("settingsTab", settingsTab);
                    view->setProperty("activePage", page);
                }
            }
        });
        QTimer::singleShot(1900, &app, [root, screenshotPath, screenshotTarget,
                                        hasTrayDirection, trayDirection, &app]() {
            if (auto *window = qobject_cast<QQuickWindow *>(root)) {
                QObject *config = window->findChild<QObject *>(QStringLiteral("islandConfig"));
                if (hasTrayDirection && config) {
                    QMetaObject::invokeMethod(config, "previewTrayDirection",
                                              Q_ARG(int, trayDirection));
                }
                QQuickWindow *target = window;
                if (screenshotTarget == QLatin1String("tray")) {
                    const auto windows = QGuiApplication::topLevelWindows();
                    for (QWindow *candidate : windows) {
                        if (candidate->objectName() == QLatin1String("trayWindow")) {
                            if (auto *quickWindow = qobject_cast<QQuickWindow *>(candidate)) {
                                target = quickWindow;
                            }
                            break;
                        }
                    }
                }
                QTimer::singleShot(300, &app, [target, screenshotPath]() {
                    const QImage image = target->grabWindow();
                    if (!image.isNull()) {
                        image.save(screenshotPath);
                    }
                    QCoreApplication::quit();
                });
            } else {
                QCoreApplication::quit();
            }
        });
    }

    return app.exec();
}
