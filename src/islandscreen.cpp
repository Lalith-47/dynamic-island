#include "islandscreen.h"

#include <LayerShellQt/Window>

#include <QEvent>
#include <QGuiApplication>
#include <QProcess>
#include <QQuickWindow>
#include <QRegion>
#include <QRegularExpression>
#include <QScreen>

IslandScreen::IslandScreen(QObject *parent)
    : QObject(parent)
{
    connect(qApp, &QGuiApplication::screenAdded, this, [this](QScreen *) {
        refresh();
    });
    connect(qApp, &QGuiApplication::screenRemoved, this, [this](QScreen *) {
        refresh();
    });
    connect(qApp, &QGuiApplication::primaryScreenChanged, this, [this](QScreen *) {
        refresh();
    });

    refresh();

    if (m_primary) {
        connect(m_primary, &QScreen::geometryChanged, this, &IslandScreen::geometryChanged);
        connect(m_primary, &QScreen::availableGeometryChanged, this, &IslandScreen::geometryChanged);
    }
}

void IslandScreen::setPrimary(QScreen *screen)
{
    if (m_primary == screen) {
        return;
    }
    if (m_primary) {
        disconnect(m_primary, &QScreen::geometryChanged, this, nullptr);
        disconnect(m_primary, &QScreen::availableGeometryChanged, this, nullptr);
    }
    m_primary = screen;
    if (m_primary) {
        connect(m_primary, &QScreen::geometryChanged, this, &IslandScreen::geometryChanged);
        connect(m_primary, &QScreen::availableGeometryChanged, this, &IslandScreen::geometryChanged);
    }
    applyToWindows();
    Q_EMIT primaryScreenChanged();
    Q_EMIT geometryChanged();
}

void IslandScreen::attachWindow(QQuickWindow *window)
{
    if (!window || m_windows.contains(window)) {
        return;
    }
    m_windows.append(window);
    if (m_primary) {
        if (LayerShellQt::Window *layer = LayerShellQt::Window::get(window)) {
            layer->setScreen(m_primary);
        }
    }
}

void IslandScreen::setInputMask(QQuickWindow *window, int x, int y, int width, int height)
{
    if (!window) {
        return;
    }
    const QRect rect(x, y, qMax(1, width), qMax(1, height));
    if (!m_masks.contains(window)) {
        window->installEventFilter(this);
        connect(window, &QObject::destroyed, this, [this, window]() {
            m_masks.remove(window);
            m_windows.removeAll(window);
        });
    }
    m_masks.insert(window, rect);
    window->setMask(QRegion(rect));
}

bool IslandScreen::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Show || event->type() == QEvent::Expose) {
        if (auto *window = qobject_cast<QQuickWindow *>(watched)) {
            if (m_masks.contains(window)) {
                window->setMask(QRegion(m_masks.value(window)));
            }
        }
    }
    return QObject::eventFilter(watched, event);
}

void IslandScreen::applyToWindows()
{
    if (!m_primary) {
        return;
    }
    for (QQuickWindow *window : std::as_const(m_windows)) {
        if (LayerShellQt::Window *layer = LayerShellQt::Window::get(window)) {
            layer->setScreen(m_primary);
        }
    }
}

QString IslandScreen::kscreenPrimaryName() const
{
    QProcess process;
    process.start(QStringLiteral("kscreen-doctor"), {QStringLiteral("-o")});
    if (!process.waitForFinished(3000) || process.exitStatus() != QProcess::NormalExit) {
        return {};
    }
    const QString output = QString::fromUtf8(process.readAllStandardOutput());
    // Strip ANSI colour codes, then track "Output: <n> <name>" blocks
    // looking for the block whose priority line reads "priority 1".
    QString clean = output;
    clean.remove(QRegularExpression(QStringLiteral("\x1b\\[[0-9;]*m")));

    QString current;
    const QRegularExpression outputRe(QStringLiteral("Output:\\s*\\d+\\s+(\\S+)"));
    const QStringList lines = clean.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QRegularExpressionMatch match = outputRe.match(line);
        if (match.hasMatch()) {
            current = match.captured(1);
        }
        if (line.contains(QStringLiteral("priority 1")) && !current.isEmpty()) {
            return current;
        }
    }
    return {};
}

void IslandScreen::refresh()
{
    const QString primaryName = kscreenPrimaryName();
    if (!primaryName.isEmpty()) {
        for (QScreen *screen : QGuiApplication::screens()) {
            if (screen->name() == primaryName) {
                setPrimary(screen);
                return;
            }
        }
    }
    // Fallback: Qt's primary screen.
    setPrimary(QGuiApplication::primaryScreen());
}

QRect IslandScreen::geometry() const
{
    QScreen *screen = m_primary ? m_primary : QGuiApplication::primaryScreen();
    return screen ? screen->geometry() : QRect();
}

QRect IslandScreen::availableGeometry() const
{
    QScreen *screen = m_primary ? m_primary : QGuiApplication::primaryScreen();
    return screen ? screen->availableGeometry() : QRect();
}
