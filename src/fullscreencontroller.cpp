#include "fullscreencontroller.h"
#include "kwinfocushelper.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QTimer>

namespace {
const QString kService = QStringLiteral("org.kde.DynamicIsland");
const QString kPath = QStringLiteral("/Fullscreen");
const QString kInterface = QStringLiteral("org.kde.DynamicIsland.Fullscreen");
const QString kScriptName = QStringLiteral("dynamic-island-fullscreen");

class FullscreenHook : public QDBusVirtualObject
{
public:
    explicit FullscreenHook(FullscreenController *owner)
        : QDBusVirtualObject(owner)
        , m_owner(owner)
    {
    }

    QString introspect(const QString &) const override
    {
        return QStringLiteral(
            "<interface name=\"org.kde.DynamicIsland.Fullscreen\">\n"
            "  <method name=\"setActive\">\n"
            "    <arg direction=\"in\" type=\"b\" name=\"active\"/>\n"
            "  </method>\n"
            "</interface>\n");
    }

    bool handleMessage(const QDBusMessage &message,
                       const QDBusConnection &connection) override
    {
        if (message.type() != QDBusMessage::MethodCallMessage
            || message.interface() != kInterface
            || message.member() != QLatin1String("setActive")) {
            return false;
        }
        connection.send(message.createReply());
        m_owner->setActive(!message.arguments().isEmpty()
                           && message.arguments().at(0).toBool());
        return true;
    }

private:
    FullscreenController *m_owner = nullptr;
};
} // namespace

FullscreenController::FullscreenController(QObject *parent)
    : QObject(parent)
{
    auto bus = QDBusConnection::sessionBus();
    bus.registerService(kService);
    m_hook = new FullscreenHook(this);
    bus.registerVirtualObject(kPath, m_hook, QDBusConnection::SingleNode);

    // Give the compositor a moment to come up before loading the watcher.
    QTimer::singleShot(1000, this, &FullscreenController::installWatcher);
}

FullscreenController::~FullscreenController()
{
    KWinFocusHelper::unloadScript(kScriptName, m_scriptPath);
    m_scriptPath.clear();

    auto bus = QDBusConnection::sessionBus();
    bus.unregisterObject(kPath);
    bus.unregisterService(kService);
}

void FullscreenController::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    Q_EMIT activeChanged();
}

void FullscreenController::installWatcher()
{
    static const QByteArray kWatcherJs = R"JS(
function reportFullscreen() {
    var w = workspace.activeWindow;
    callDBus("org.kde.DynamicIsland", "/Fullscreen", "org.kde.DynamicIsland.Fullscreen",
             "setActive", !!(w && w.fullScreen));
}
var watched = {};
function windowKey(w) {
    return String(w.internalId || w.windowId || w);
}
function unwatchWindow(w) {
    if (!w) {
        return;
    }
    var id = windowKey(w);
    if (watched[id]) {
        delete watched[id];
    }
}
function watchWindow(w) {
    if (!w) {
        return;
    }
    var id = windowKey(w);
    if (watched[id]) {
        return;
    }
    watched[id] = true;
    w.fullScreenChanged.connect(function() {
        if (workspace.activeWindow === w) {
            reportFullscreen();
        }
    });
    if (w.closed && typeof w.closed.connect === "function") {
        w.closed.connect(function() {
            unwatchWindow(w);
        });
    }
}
workspace.windowActivated.connect(function() {
    watchWindow(workspace.activeWindow);
    reportFullscreen();
});
workspace.windowAdded.connect(watchWindow);
if (workspace.windowRemoved && typeof workspace.windowRemoved.connect === "function") {
    workspace.windowRemoved.connect(unwatchWindow);
}
var windows = workspace.windowList();
for (var i = 0; i < windows.length; i++) {
    watchWindow(windows[i]);
}
reportFullscreen();
)JS";

    if (!m_scriptPath.isEmpty()) {
        KWinFocusHelper::unloadScript(kScriptName, m_scriptPath);
        m_scriptPath.clear();
    }
    KWinFocusHelper::writeAndRunScript(kScriptName, kWatcherJs, &m_scriptPath);
}
