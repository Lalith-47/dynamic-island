#include "islandconfig.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QTimer>

IslandConfig::IslandConfig(QObject *parent)
    : QObject(parent)
{
    KConfigGroup group = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"))
                             ->group(QStringLiteral("General"));

    m_colorMode = group.readEntry("colorMode", 0);
    m_customColor = group.readEntry("customColor", QColor(QStringLiteral("#111115")));
    m_customAccent = group.readEntry("customAccent", QColor(QStringLiteral("#ff6b45")));
    m_opacity = qBound(0.35, group.readEntry("opacity", 96) / 100.0, 1.0);
    m_reserveSpace = group.readEntry("reserveSpace", true);
    m_hasCustomTopGap = group.hasKey("topGap");
    m_alignTopPanel = group.readEntry("alignTopPanel", true);

    auto plasmaConfig = KSharedConfig::openConfig(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
    m_plasmaWatcher = KConfigWatcher::create(plasmaConfig);
    connect(m_plasmaWatcher.data(), &KConfigWatcher::configChanged, this, [this]() {
        refreshTopPanel();
    });
    refreshTopPanel();

    const int defaultGap = (m_hasTopPanel && m_alignTopPanel) ? 38 : 26;
    m_topGap = qBound(0, group.readEntry("topGap", defaultGap), 48);
}

void IslandConfig::refreshTopPanel()
{
    auto plasmaConfig = KSharedConfig::openConfig(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
    plasmaConfig->reparseConfiguration();

    bool found = false;
    const KConfigGroup containments = plasmaConfig->group(QStringLiteral("Containments"));
    for (const QString &id : containments.groupList()) {
        const KConfigGroup panel = containments.group(id);
        if (panel.readEntry(QStringLiteral("plugin"), QString()) == QLatin1String("org.kde.panel")
            && panel.readEntry(QStringLiteral("location"), 0) == 3) {
            found = true;
            break;
        }
    }

    const bool changed = (m_hasTopPanel != found);
    if (changed) {
        m_hasTopPanel = found;
        Q_EMIT hasTopPanelChanged();
        if (!m_hasCustomTopGap) {
            const int nextGap = (m_hasTopPanel && m_alignTopPanel) ? 38 : 26;
            if (m_topGap != nextGap) {
                m_topGap = nextGap;
                Q_EMIT topGapChanged();
            }
        }
    }

    if (m_hasTopPanel && m_alignTopPanel) {
        syncTopPanels(true);
    }
}

void IslandConfig::syncTopPanels(bool align)
{
    const QString script = align
        ? QStringLiteral(
              "var ps = panels();"
              "for (var i = 0; i < ps.length; i++) {"
              "  if (ps[i].location === 'top') {"
              "    if (ps[i].hiding !== 'dodgewindows') ps[i].hiding = 'dodgewindows';"
              "    if (ps[i].height !== 34) ps[i].height = 34;"
              "  }"
              "}")
        : QStringLiteral(
              "var ps = panels();"
              "for (var i = 0; i < ps.length; i++) {"
              "  if (ps[i].location === 'top' && ps[i].hiding === 'dodgewindows') {"
              "    ps[i].hiding = 'none';"
              "  }"
              "}");

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.plasmashell"),
        QStringLiteral("/PlasmaShell"),
        QStringLiteral("org.kde.PlasmaShell"),
        QStringLiteral("evaluateScript"));
    msg << script;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void IslandConfig::setAlignTopPanel(bool align)
{
    if (m_alignTopPanel == align) {
        return;
    }
    m_alignTopPanel = align;

    KConfigGroup group = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"))
                             ->group(QStringLiteral("General"));
    group.writeEntry("alignTopPanel", m_alignTopPanel);
    group.syncNow();

    if (m_hasTopPanel) {
        syncTopPanels(m_alignTopPanel);
    }

    Q_EMIT alignTopPanelChanged();
}

void IslandConfig::setTopGap(int gap)
{
    const int clamped = qBound(0, gap, 48);
    if (m_topGap == clamped) {
        return;
    }
    m_topGap = clamped;
    m_hasCustomTopGap = true;

    KConfigGroup group = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"))
                             ->group(QStringLiteral("General"));
    group.writeEntry("topGap", m_topGap);
    group.syncNow();

    Q_EMIT topGapChanged();
}
