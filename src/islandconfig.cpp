#include "islandconfig.h"

#include <KConfigGroup>
#include <KSharedConfig>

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
    m_topGap = qBound(0, group.readEntry("topGap", 26), 48);
}

void IslandConfig::setTopGap(int gap)
{
    const int clamped = qBound(0, gap, 48);
    if (m_topGap == clamped) {
        return;
    }
    m_topGap = clamped;

    KConfigGroup group = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"))
                             ->group(QStringLiteral("General"));
    group.writeEntry("topGap", m_topGap);
    group.syncNow();

    Q_EMIT topGapChanged();
}
