#include "hotkeycontroller.h"

#include <KGlobalAccel>
#include <QAction>
#include <QKeySequence>
#include <QProcess>

namespace {
const QString kComponentName = QStringLiteral("dynamic-island");
const QString kComponentDisplayName = QStringLiteral("Dynamic Island");
} // namespace

HotkeyController::HotkeyController(QObject *parent)
    : QObject(parent)
{
    m_toggleAction = new QAction(this);
    m_toggleAction->setObjectName(QStringLiteral("toggle-visible"));
    m_toggleAction->setText(QStringLiteral("Toggle Dynamic Island"));
    m_toggleAction->setProperty("componentName", kComponentName);
    m_toggleAction->setProperty("componentDisplayName", kComponentDisplayName);

    m_lookupAction = new QAction(this);
    m_lookupAction->setObjectName(QStringLiteral("quick-lookup"));
    m_lookupAction->setText(QStringLiteral("Quick Lookup"));
    m_lookupAction->setProperty("componentName", kComponentName);
    m_lookupAction->setProperty("componentDisplayName", kComponentDisplayName);

    const bool toggleOk = KGlobalAccel::setGlobalShortcut(
        m_toggleAction, QKeySequence(QStringLiteral("Ctrl+Alt+D")));
    const bool lookupOk = KGlobalAccel::setGlobalShortcut(
        m_lookupAction, QKeySequence(QStringLiteral("Ctrl+Alt+Space")));
    m_available = toggleOk || lookupOk;

    connect(m_toggleAction, &QAction::triggered, this, &HotkeyController::toggleVisibleRequested);
    connect(m_lookupAction, &QAction::triggered, this, &HotkeyController::quickLookupRequested);
    connect(KGlobalAccel::self(), &KGlobalAccel::globalShortcutChanged, this,
            [this](QAction *action, const QKeySequence &) {
                if (action == m_toggleAction || action == m_lookupAction) {
                    Q_EMIT shortcutsChanged();
                }
            });
}

QString HotkeyController::formatShortcut(const QAction *action) const
{
    if (!action) {
        return {};
    }
    const QList<QKeySequence> shortcuts = KGlobalAccel::self()->shortcut(action);
    if (shortcuts.isEmpty()) {
        return {};
    }
    return shortcuts.first().toString(QKeySequence::NativeText);
}

QString HotkeyController::toggleShortcut() const
{
    return formatShortcut(m_toggleAction);
}

QString HotkeyController::lookupShortcut() const
{
    return formatShortcut(m_lookupAction);
}

void HotkeyController::openShortcutSettings()
{
    QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_keys")});
}
