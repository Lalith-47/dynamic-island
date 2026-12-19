#include "islandconfig.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QTimer>
#include <QtGlobal>

IslandConfig::IslandConfig(QObject *parent)
    : QObject(parent)
{
    auto plasmaConfig = KSharedConfig::openConfig(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
    m_plasmaWatcher = KConfigWatcher::create(plasmaConfig);
    connect(m_plasmaWatcher.data(), &KConfigWatcher::configChanged, this, [this]() {
        refreshTopPanel();
    });

    auto selfConfig = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"));
    m_selfWatcher = KConfigWatcher::create(selfConfig);
    connect(m_selfWatcher.data(), &KConfigWatcher::configChanged, this, [this]() {
        reloadOwnConfig();
    });

    refreshTopPanel();
    reloadOwnConfig();

    // With phase-0 autostart the shell's panel may not be in its config yet.
    // Re-read once it has had time to appear so the top gap stays correct.
    QTimer::singleShot(1200, this, &IslandConfig::refreshTopPanel);
}

void IslandConfig::reloadOwnConfig()
{
    auto config = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"));
    config->reparseConfiguration();
    const KConfigGroup group = config->group(QStringLiteral("General"));

    const int nextMode = qBound(0, group.readEntry("colorMode", 0), 2);
    const QColor nextColor = group.readEntry("customColor", QColor(QStringLiteral("#111115")));
    const QColor nextAccent = group.readEntry("customAccent", QColor(QStringLiteral("#ff6b45")));
    const QColor nextText = group.readEntry("customTextColor", QColor(QStringLiteral("#f5f5f7")));
    const qreal nextOpacity = qBound(0.35, group.readEntry("opacity", 96) / 100.0, 1.0);
    const bool nextDarkOutline = group.readEntry("darkOutline", true);
    const bool envNoHover = qEnvironmentVariableIsSet("DYNAMIC_ISLAND_NO_HOVER");
    const bool nextHover = envNoHover ? false : group.readEntry("hoverToOpen", true);
    const bool nextAlign = group.readEntry("alignTopPanel", false);

    const bool nextReserveSpace = group.readEntry("reserveSpace", true);
    m_hasCustomTopGap = group.hasKey("topGap");
    const int defaultGap = (m_hasTopPanel && nextAlign) ? 38 : 26;
    const int nextGap = qBound(0, group.readEntry("topGap", defaultGap), 48);

    const double nextUiScale = qBound(0.8, group.readEntry("uiScale", 1.0), 1.5);
    const double nextFontScale = qBound(0.8, group.readEntry("fontScale", 1.0), 2.0);
    const QString nextFontFamily = group.readEntry("fontFamily", QString());
    const int nextClock24Hour = qBound(-1, group.readEntry("clock24Hour", -1), 1);
    const bool nextClockShowSeconds = group.readEntry("clockShowSeconds", false);
    const QString nextDatePattern = group.readEntry("datePattern", QString());
    const QString nextThemeId = group.readEntry("themeId", QStringLiteral("obsidian"));
    const QString nextShapeStyle = group.readEntry("shapeStyle", QStringLiteral("pill"));
    const bool nextPinnedOpen = group.readEntry("pinnedOpen", false);
    const bool nextBlurEnabled = group.readEntry("blurEnabled", false);
    const bool nextGlassTexture = group.readEntry("glassTexture", false);
    const bool nextHoverOnlyMode = group.readEntry("hoverOnlyMode", false);
    const QString nextAnimationStyle = group.readEntry("animationStyle", QStringLiteral("default"));
    const double nextAnimationSpeed = qBound(0.0, group.readEntry("animationSpeed", 1.0), 2.0);
    const int nextTargetFps = qBound(0, group.readEntry("targetFps", 0), 240);
    const bool nextAllowNotifFallback = group.readEntry("allowNotificationServerFallback", false);

    const bool nextHud = group.readEntry("hudEnabled", true);
    const bool nextTimer = group.readEntry("timerEnabled", true);
    const bool nextAlerts = group.readEntry("systemAlertsEnabled", true);
    const bool nextTray = group.readEntry("trayEnabled", true);
    const int nextTrayDirection = qBound(0, group.readEntry("trayDirection", 0), 2);
    const bool nextNotifs = group.readEntry("notificationsEnabled", true);
    const int nextNotifDirection = qBound(0, group.readEntry("notificationDirection", 0), 2);
    const bool nextDisablePopups = group.readEntry("disableNotificationPopups", false);

    const bool appChanged = (m_colorMode != nextMode || m_customColor != nextColor
                             || m_customAccent != nextAccent || m_customTextColor != nextText
                             || !qFuzzyCompare(m_opacity, nextOpacity)
                             || m_darkOutline != nextDarkOutline);
    m_colorMode = nextMode;
    m_customColor = nextColor;
    m_customAccent = nextAccent;
    m_customTextColor = nextText;
    m_opacity = nextOpacity;
    m_darkOutline = nextDarkOutline;
    if (appChanged) {
        Q_EMIT appearanceChanged();
    }

    if (m_hoverToOpen != nextHover) {
        m_hoverToOpen = nextHover;
        Q_EMIT hoverToOpenChanged();
    }
    if (m_reserveSpace != nextReserveSpace) {
        m_reserveSpace = nextReserveSpace;
        Q_EMIT reserveSpaceChanged();
    }
    if (m_alignTopPanel != nextAlign) {
        m_alignTopPanel = nextAlign;
        Q_EMIT alignTopPanelChanged();
    }
    if (m_topGap != nextGap) {
        m_topGap = nextGap;
        Q_EMIT topGapChanged();
    }

    if (!qFuzzyCompare(m_uiScale, nextUiScale)) {
        m_uiScale = nextUiScale;
        Q_EMIT uiScaleChanged();
    }
    if (!qFuzzyCompare(m_fontScale, nextFontScale)) {
        m_fontScale = nextFontScale;
        Q_EMIT fontScaleChanged();
    }
    if (m_fontFamily != nextFontFamily) {
        m_fontFamily = nextFontFamily;
        Q_EMIT fontFamilyChanged();
    }
    if (m_clock24Hour != nextClock24Hour) {
        m_clock24Hour = nextClock24Hour;
        Q_EMIT clock24HourChanged();
    }
    if (m_clockShowSeconds != nextClockShowSeconds) {
        m_clockShowSeconds = nextClockShowSeconds;
        Q_EMIT clockShowSecondsChanged();
    }
    if (m_datePattern != nextDatePattern) {
        m_datePattern = nextDatePattern;
        Q_EMIT datePatternChanged();
    }
    if (m_themeId != nextThemeId) {
        m_themeId = nextThemeId;
        Q_EMIT themeIdChanged();
    }
    if (m_shapeStyle != nextShapeStyle) {
        m_shapeStyle = nextShapeStyle;
        Q_EMIT shapeStyleChanged();
    }
    if (m_pinnedOpen != nextPinnedOpen) {
        m_pinnedOpen = nextPinnedOpen;
        Q_EMIT pinnedOpenChanged();
    }
    if (m_blurEnabled != nextBlurEnabled) {
        m_blurEnabled = nextBlurEnabled;
        Q_EMIT blurEnabledChanged();
    }
    if (m_glassTexture != nextGlassTexture) {
        m_glassTexture = nextGlassTexture;
        Q_EMIT glassTextureChanged();
    }
    if (m_hoverOnlyMode != nextHoverOnlyMode) {
        m_hoverOnlyMode = nextHoverOnlyMode;
        Q_EMIT hoverOnlyModeChanged();
    }
    if (m_animationStyle != nextAnimationStyle) {
        m_animationStyle = nextAnimationStyle;
        Q_EMIT animationStyleChanged();
    }
    if (!qFuzzyCompare(m_animationSpeed, nextAnimationSpeed)) {
        m_animationSpeed = nextAnimationSpeed;
        Q_EMIT animationSpeedChanged();
    }
    if (m_targetFps != nextTargetFps) {
        m_targetFps = nextTargetFps;
        Q_EMIT targetFpsChanged();
    }
    if (m_allowNotificationServerFallback != nextAllowNotifFallback) {
        m_allowNotificationServerFallback = nextAllowNotifFallback;
        Q_EMIT allowNotificationServerFallbackChanged();
    }

    const bool actChanged = (m_hudEnabled != nextHud || m_timerEnabled != nextTimer
                             || m_systemAlertsEnabled != nextAlerts || m_trayEnabled != nextTray);
    m_hudEnabled = nextHud;
    m_timerEnabled = nextTimer;
    m_systemAlertsEnabled = nextAlerts;
    m_trayEnabled = nextTray;

    const bool directionChanged = (m_trayDirection != nextTrayDirection);
    m_trayDirection = nextTrayDirection;
    const bool notifChanged = (m_notificationsEnabled != nextNotifs);
    m_notificationsEnabled = nextNotifs;
    const bool notifDirChanged = (m_notificationDirection != nextNotifDirection);
    m_notificationDirection = nextNotifDirection;
    const bool popupsChanged = (m_disableNotificationPopups != nextDisablePopups);
    m_disableNotificationPopups = nextDisablePopups;
    if (actChanged) {
        Q_EMIT activitiesChanged();
    }
    if (directionChanged) {
        Q_EMIT trayDirectionChanged();
    }
    if (notifChanged) {
        Q_EMIT notificationsConfigChanged();
    }
    if (notifDirChanged) {
        Q_EMIT notificationDirectionChanged();
    }
    if (popupsChanged) {
        Q_EMIT notificationPopupsChanged();
    }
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

static void saveEntry(const char *key, const QVariant &value)
{
    KConfigGroup group = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"))
                             ->group(QStringLiteral("General"));
    group.writeEntry(key, value);
    // Debounced async flush prevents GUI-thread disk stalls during slider drags.
    group.syncLater();
}

void IslandConfig::setColorMode(int mode)
{
    const int clamped = qBound(0, mode, 2);
    if (m_colorMode == clamped) {
        return;
    }
    m_colorMode = clamped;
    saveEntry("colorMode", m_colorMode);
    Q_EMIT appearanceChanged();
}

static QColor parseHexColor(const QString &raw)
{
    QString s = raw.trimmed();
    if (!s.startsWith(QLatin1Char('#'))) {
        s.prepend(QLatin1Char('#'));
    }
    if (s.size() != 7 && s.size() != 9) {
        return {};
    }
    return QColor::fromString(s);
}

void IslandConfig::setCustomColor(const QColor &color)
{
    if (!color.isValid() || m_customColor == color) {
        return;
    }
    m_customColor = color;
    saveEntry("customColor", m_customColor.name(QColor::HexRgb));
    Q_EMIT appearanceChanged();
}

void IslandConfig::setCustomAccent(const QColor &color)
{
    if (!color.isValid() || m_customAccent == color) {
        return;
    }
    m_customAccent = color;
    saveEntry("customAccent", m_customAccent.name(QColor::HexRgb));
    Q_EMIT appearanceChanged();
}

void IslandConfig::setCustomTextColor(const QColor &color)
{
    if (!color.isValid() || m_customTextColor == color) {
        return;
    }
    m_customTextColor = color;
    saveEntry("customTextColor", m_customTextColor.name(QColor::HexRgb));
    Q_EMIT appearanceChanged();
}

bool IslandConfig::setCustomColorHex(const QString &hex)
{
    const QColor c = parseHexColor(hex);
    if (!c.isValid()) {
        return false;
    }
    setCustomColor(c);
    return true;
}

bool IslandConfig::setCustomAccentHex(const QString &hex)
{
    const QColor c = parseHexColor(hex);
    if (!c.isValid()) {
        return false;
    }
    setCustomAccent(c);
    return true;
}

bool IslandConfig::setCustomTextColorHex(const QString &hex)
{
    const QColor c = parseHexColor(hex);
    if (!c.isValid()) {
        return false;
    }
    setCustomTextColor(c);
    return true;
}

void IslandConfig::setOpacity(qreal opacity)
{
    const qreal clamped = qBound(0.35, opacity, 1.0);
    if (qFuzzyCompare(m_opacity, clamped)) {
        return;
    }
    m_opacity = clamped;
    saveEntry("opacity", qRound(m_opacity * 100.0));
    Q_EMIT appearanceChanged();
}

void IslandConfig::setDarkOutline(bool enabled)
{
    if (m_darkOutline == enabled) {
        return;
    }
    m_darkOutline = enabled;
    saveEntry("darkOutline", m_darkOutline);
    Q_EMIT appearanceChanged();
}

void IslandConfig::setHoverToOpen(bool enabled)
{
    if (qEnvironmentVariableIsSet("DYNAMIC_ISLAND_NO_HOVER")) {
        enabled = false;
    }
    if (m_hoverToOpen == enabled) {
        return;
    }
    m_hoverToOpen = enabled;
    saveEntry("hoverToOpen", m_hoverToOpen);
    Q_EMIT hoverToOpenChanged();
}

void IslandConfig::setAlignTopPanel(bool align)
{
    if (m_alignTopPanel == align) {
        return;
    }
    m_alignTopPanel = align;
    saveEntry("alignTopPanel", m_alignTopPanel);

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
    saveEntry("topGap", m_topGap);
    Q_EMIT topGapChanged();
}

void IslandConfig::setHudEnabled(bool enabled)
{
    if (m_hudEnabled == enabled) {
        return;
    }
    m_hudEnabled = enabled;
    saveEntry("hudEnabled", m_hudEnabled);
    Q_EMIT activitiesChanged();
}

void IslandConfig::setTimerEnabled(bool enabled)
{
    if (m_timerEnabled == enabled) {
        return;
    }
    m_timerEnabled = enabled;
    saveEntry("timerEnabled", m_timerEnabled);
    Q_EMIT activitiesChanged();
}

void IslandConfig::setSystemAlertsEnabled(bool enabled)
{
    if (m_systemAlertsEnabled == enabled) {
        return;
    }
    m_systemAlertsEnabled = enabled;
    saveEntry("systemAlertsEnabled", m_systemAlertsEnabled);
    Q_EMIT activitiesChanged();
}

void IslandConfig::setTrayEnabled(bool enabled)
{
    if (m_trayEnabled == enabled) {
        return;
    }
    m_trayEnabled = enabled;
    saveEntry("trayEnabled", m_trayEnabled);
    Q_EMIT activitiesChanged();
}

void IslandConfig::setTrayDirection(int direction)
{
    const int clamped = qBound(0, direction, 2);
    if (m_trayDirection == clamped) {
        return;
    }
    m_trayDirection = clamped;
    saveEntry("trayDirection", m_trayDirection);
    Q_EMIT trayDirectionChanged();
}

void IslandConfig::previewTrayDirection(int direction)
{
    const int clamped = qBound(0, direction, 2);
    if (m_trayDirection == clamped) {
        return;
    }
    m_trayDirection = clamped;
    Q_EMIT trayDirectionChanged();
}

void IslandConfig::setNotificationsEnabled(bool enabled)
{
    if (m_notificationsEnabled == enabled) {
        return;
    }
    m_notificationsEnabled = enabled;
    saveEntry("notificationsEnabled", m_notificationsEnabled);
    Q_EMIT notificationsConfigChanged();
}

void IslandConfig::setNotificationDirection(int direction)
{
    const int clamped = qBound(0, direction, 2);
    if (m_notificationDirection == clamped) {
        return;
    }
    m_notificationDirection = clamped;
    saveEntry("notificationDirection", m_notificationDirection);
    Q_EMIT notificationDirectionChanged();
}

void IslandConfig::setDisableNotificationPopups(bool enabled)
{
    if (m_disableNotificationPopups == enabled) {
        return;
    }
    m_disableNotificationPopups = enabled;
    saveEntry("disableNotificationPopups", m_disableNotificationPopups);
    Q_EMIT notificationPopupsChanged();
}

void IslandConfig::setUiScale(double scale)
{
    const double clamped = qBound(0.8, scale, 1.5);
    if (qFuzzyCompare(m_uiScale, clamped)) {
        return;
    }
    m_uiScale = clamped;
    saveEntry("uiScale", m_uiScale);
    Q_EMIT uiScaleChanged();
}

void IslandConfig::setFontScale(double scale)
{
    const double clamped = qBound(0.8, scale, 2.0);
    if (qFuzzyCompare(m_fontScale, clamped)) {
        return;
    }
    m_fontScale = clamped;
    saveEntry("fontScale", m_fontScale);
    Q_EMIT fontScaleChanged();
}

void IslandConfig::setFontFamily(const QString &family)
{
    if (m_fontFamily == family) {
        return;
    }
    m_fontFamily = family;
    saveEntry("fontFamily", m_fontFamily);
    Q_EMIT fontFamilyChanged();
}

void IslandConfig::setClock24Hour(int mode)
{
    const int clamped = qBound(-1, mode, 1);
    if (m_clock24Hour == clamped) {
        return;
    }
    m_clock24Hour = clamped;
    saveEntry("clock24Hour", m_clock24Hour);
    Q_EMIT clock24HourChanged();
}

void IslandConfig::setClockShowSeconds(bool show)
{
    if (m_clockShowSeconds == show) {
        return;
    }
    m_clockShowSeconds = show;
    saveEntry("clockShowSeconds", m_clockShowSeconds);
    Q_EMIT clockShowSecondsChanged();
}

void IslandConfig::setDatePattern(const QString &pattern)
{
    if (m_datePattern == pattern) {
        return;
    }
    m_datePattern = pattern;
    saveEntry("datePattern", m_datePattern);
    Q_EMIT datePatternChanged();
}

void IslandConfig::setThemeId(const QString &id)
{
    if (m_themeId == id) {
        return;
    }
    m_themeId = id;
    saveEntry("themeId", m_themeId);
    Q_EMIT themeIdChanged();
}

void IslandConfig::setShapeStyle(const QString &style)
{
    if (m_shapeStyle == style) {
        return;
    }
    m_shapeStyle = style;
    saveEntry("shapeStyle", m_shapeStyle);
    Q_EMIT shapeStyleChanged();
}

void IslandConfig::setPinnedOpen(bool pinned)
{
    if (m_pinnedOpen == pinned) {
        return;
    }
    m_pinnedOpen = pinned;
    saveEntry("pinnedOpen", m_pinnedOpen);
    Q_EMIT pinnedOpenChanged();
}

void IslandConfig::setBlurEnabled(bool enabled)
{
    if (m_blurEnabled == enabled) {
        return;
    }
    m_blurEnabled = enabled;
    saveEntry("blurEnabled", m_blurEnabled);
    Q_EMIT blurEnabledChanged();
}

void IslandConfig::setGlassTexture(bool enabled)
{
    if (m_glassTexture == enabled) {
        return;
    }
    m_glassTexture = enabled;
    saveEntry("glassTexture", m_glassTexture);
    Q_EMIT glassTextureChanged();
}

void IslandConfig::setHoverOnlyMode(bool enabled)
{
    if (m_hoverOnlyMode == enabled) {
        return;
    }
    m_hoverOnlyMode = enabled;
    saveEntry("hoverOnlyMode", m_hoverOnlyMode);
    Q_EMIT hoverOnlyModeChanged();
}

void IslandConfig::setAnimationStyle(const QString &style)
{
    if (m_animationStyle == style) {
        return;
    }
    m_animationStyle = style;
    saveEntry("animationStyle", m_animationStyle);
    Q_EMIT animationStyleChanged();
}

void IslandConfig::setAnimationSpeed(double speed)
{
    const double clamped = qBound(0.0, speed, 2.0);
    if (qFuzzyCompare(m_animationSpeed, clamped)) {
        return;
    }
    m_animationSpeed = clamped;
    saveEntry("animationSpeed", m_animationSpeed);
    Q_EMIT animationSpeedChanged();
}

void IslandConfig::setTargetFps(int fps)
{
    const int clamped = qBound(0, fps, 240);
    if (m_targetFps == clamped) {
        return;
    }
    m_targetFps = clamped;
    saveEntry("targetFps", m_targetFps);
    Q_EMIT targetFpsChanged();
}

void IslandConfig::setAllowNotificationServerFallback(bool allow)
{
    if (m_allowNotificationServerFallback == allow) {
        return;
    }
    m_allowNotificationServerFallback = allow;
    saveEntry("allowNotificationServerFallback", m_allowNotificationServerFallback);
    Q_EMIT allowNotificationServerFallbackChanged();
}
