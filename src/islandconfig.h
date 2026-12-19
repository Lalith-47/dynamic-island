#pragma once

#include <KConfigWatcher>

#include <QColor>
#include <QObject>
#include <QString>

/**
 * Persistent configuration object backed by ~/.config/dynamicislandrc,
 * plus live detection of KDE Plasma top-edge panels.
 */
class IslandConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int colorMode READ colorMode WRITE setColorMode NOTIFY appearanceChanged)
    Q_PROPERTY(QColor customColor READ customColor WRITE setCustomColor NOTIFY appearanceChanged)
    Q_PROPERTY(QColor customAccent READ customAccent WRITE setCustomAccent NOTIFY appearanceChanged)
    Q_PROPERTY(QColor customTextColor READ customTextColor WRITE setCustomTextColor NOTIFY appearanceChanged)
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity NOTIFY appearanceChanged)
    Q_PROPERTY(bool darkOutline READ darkOutline WRITE setDarkOutline NOTIFY appearanceChanged)
    Q_PROPERTY(bool hoverToOpen READ hoverToOpen WRITE setHoverToOpen NOTIFY hoverToOpenChanged)
    Q_PROPERTY(bool reserveSpace READ reserveSpace NOTIFY reserveSpaceChanged)
    Q_PROPERTY(int topGap READ topGap WRITE setTopGap NOTIFY topGapChanged)
    Q_PROPERTY(bool hasTopPanel READ hasTopPanel NOTIFY hasTopPanelChanged)
    Q_PROPERTY(bool alignTopPanel READ alignTopPanel WRITE setAlignTopPanel NOTIFY alignTopPanelChanged)

    // Phase 1 theme, typography, clock, behavior, and performance settings
    Q_PROPERTY(double uiScale READ uiScale WRITE setUiScale NOTIFY uiScaleChanged)
    Q_PROPERTY(double fontScale READ fontScale WRITE setFontScale NOTIFY fontScaleChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily WRITE setFontFamily NOTIFY fontFamilyChanged)
    Q_PROPERTY(int clock24Hour READ clock24Hour WRITE setClock24Hour NOTIFY clock24HourChanged)
    Q_PROPERTY(bool clockShowSeconds READ clockShowSeconds WRITE setClockShowSeconds NOTIFY clockShowSecondsChanged)
    Q_PROPERTY(QString datePattern READ datePattern WRITE setDatePattern NOTIFY datePatternChanged)
    Q_PROPERTY(QString themeId READ themeId WRITE setThemeId NOTIFY themeIdChanged)
    Q_PROPERTY(QString shapeStyle READ shapeStyle WRITE setShapeStyle NOTIFY shapeStyleChanged)
    Q_PROPERTY(bool pinnedOpen READ pinnedOpen WRITE setPinnedOpen NOTIFY pinnedOpenChanged)
    Q_PROPERTY(bool blurEnabled READ blurEnabled WRITE setBlurEnabled NOTIFY blurEnabledChanged)
    Q_PROPERTY(bool glassTexture READ glassTexture WRITE setGlassTexture NOTIFY glassTextureChanged)
    Q_PROPERTY(bool hoverOnlyMode READ hoverOnlyMode WRITE setHoverOnlyMode NOTIFY hoverOnlyModeChanged)
    Q_PROPERTY(QString animationStyle READ animationStyle WRITE setAnimationStyle NOTIFY animationStyleChanged)
    Q_PROPERTY(double animationSpeed READ animationSpeed WRITE setAnimationSpeed NOTIFY animationSpeedChanged)
    Q_PROPERTY(int targetFps READ targetFps WRITE setTargetFps NOTIFY targetFpsChanged)
    Q_PROPERTY(bool allowNotificationServerFallback READ allowNotificationServerFallback
               WRITE setAllowNotificationServerFallback NOTIFY allowNotificationServerFallbackChanged)

    // Section 3 Live Activities toggles
    Q_PROPERTY(bool hudEnabled READ hudEnabled WRITE setHudEnabled NOTIFY activitiesChanged)
    Q_PROPERTY(bool timerEnabled READ timerEnabled WRITE setTimerEnabled NOTIFY activitiesChanged)
    Q_PROPERTY(bool systemAlertsEnabled READ systemAlertsEnabled WRITE setSystemAlertsEnabled NOTIFY activitiesChanged)
    Q_PROPERTY(bool trayEnabled READ trayEnabled WRITE setTrayEnabled NOTIFY activitiesChanged)
    Q_PROPERTY(int trayDirection READ trayDirection WRITE setTrayDirection
               NOTIFY trayDirectionChanged)
    Q_PROPERTY(bool notificationsEnabled READ notificationsEnabled WRITE setNotificationsEnabled
               NOTIFY notificationsConfigChanged)
    Q_PROPERTY(int notificationDirection READ notificationDirection WRITE setNotificationDirection
               NOTIFY notificationDirectionChanged)
    Q_PROPERTY(bool disableNotificationPopups READ disableNotificationPopups
               WRITE setDisableNotificationPopups NOTIFY notificationPopupsChanged)

public:
    explicit IslandConfig(QObject *parent = nullptr);

    int colorMode() const { return m_colorMode; }
    QColor customColor() const { return m_customColor; }
    QColor customAccent() const { return m_customAccent; }
    QColor customTextColor() const { return m_customTextColor; }
    qreal opacity() const { return m_opacity; }
    bool darkOutline() const { return m_darkOutline; }
    bool hoverToOpen() const { return m_hoverToOpen; }
    bool reserveSpace() const { return m_reserveSpace; }
    int topGap() const { return m_topGap; }
    bool hasTopPanel() const { return m_hasTopPanel; }
    bool alignTopPanel() const { return m_alignTopPanel; }

    double uiScale() const { return m_uiScale; }
    double fontScale() const { return m_fontScale; }
    QString fontFamily() const { return m_fontFamily; }
    int clock24Hour() const { return m_clock24Hour; }
    bool clockShowSeconds() const { return m_clockShowSeconds; }
    QString datePattern() const { return m_datePattern; }
    QString themeId() const { return m_themeId; }
    QString shapeStyle() const { return m_shapeStyle; }
    bool pinnedOpen() const { return m_pinnedOpen; }
    bool blurEnabled() const { return m_blurEnabled; }
    bool glassTexture() const { return m_glassTexture; }
    bool hoverOnlyMode() const { return m_hoverOnlyMode; }
    QString animationStyle() const { return m_animationStyle; }
    double animationSpeed() const { return m_animationSpeed; }
    int targetFps() const { return m_targetFps; }
    bool allowNotificationServerFallback() const { return m_allowNotificationServerFallback; }

    bool hudEnabled() const { return m_hudEnabled; }
    bool timerEnabled() const { return m_timerEnabled; }
    bool systemAlertsEnabled() const { return m_systemAlertsEnabled; }
    bool trayEnabled() const { return m_trayEnabled; }
    int trayDirection() const { return m_trayDirection; }
    bool notificationsEnabled() const { return m_notificationsEnabled; }
    int notificationDirection() const { return m_notificationDirection; }
    bool disableNotificationPopups() const { return m_disableNotificationPopups; }

    void setColorMode(int mode);
    void setCustomColor(const QColor &color);
    void setCustomAccent(const QColor &color);
    void setCustomTextColor(const QColor &color);
    void setOpacity(qreal opacity);
    void setDarkOutline(bool enabled);
    void setHoverToOpen(bool enabled);
    void setTopGap(int gap);
    void setAlignTopPanel(bool align);
    void setUiScale(double scale);
    void setFontScale(double scale);
    void setFontFamily(const QString &family);
    void setClock24Hour(int mode);
    void setClockShowSeconds(bool show);
    void setDatePattern(const QString &pattern);
    void setThemeId(const QString &id);
    void setShapeStyle(const QString &style);
    void setPinnedOpen(bool pinned);
    void setBlurEnabled(bool enabled);
    void setGlassTexture(bool enabled);
    void setHoverOnlyMode(bool enabled);
    void setAnimationStyle(const QString &style);
    void setAnimationSpeed(double speed);
    void setTargetFps(int fps);
    void setAllowNotificationServerFallback(bool allow);
    void setHudEnabled(bool enabled);
    void setTimerEnabled(bool enabled);
    void setSystemAlertsEnabled(bool enabled);
    void setTrayEnabled(bool enabled);
    void setTrayDirection(int direction);
    void setNotificationsEnabled(bool enabled);
    void setNotificationDirection(int direction);
    void setDisableNotificationPopups(bool enabled);

    Q_INVOKABLE bool setCustomColorHex(const QString &hex);
    Q_INVOKABLE bool setCustomAccentHex(const QString &hex);
    Q_INVOKABLE bool setCustomTextColorHex(const QString &hex);
    Q_INVOKABLE void previewTrayDirection(int direction);

Q_SIGNALS:
    void appearanceChanged();
    void hoverToOpenChanged();
    void reserveSpaceChanged();
    void topGapChanged();
    void hasTopPanelChanged();
    void alignTopPanelChanged();
    void uiScaleChanged();
    void fontScaleChanged();
    void fontFamilyChanged();
    void clock24HourChanged();
    void clockShowSecondsChanged();
    void datePatternChanged();
    void themeIdChanged();
    void shapeStyleChanged();
    void pinnedOpenChanged();
    void blurEnabledChanged();
    void glassTextureChanged();
    void hoverOnlyModeChanged();
    void animationStyleChanged();
    void animationSpeedChanged();
    void targetFpsChanged();
    void allowNotificationServerFallbackChanged();
    void activitiesChanged();
    void trayDirectionChanged();
    void notificationsConfigChanged();
    void notificationDirectionChanged();
    void notificationPopupsChanged();

private:
    void reloadOwnConfig();
    void refreshTopPanel();
    void syncTopPanels(bool align);

    int m_colorMode = 0;
    QColor m_customColor = QStringLiteral("#111115");
    QColor m_customAccent = QStringLiteral("#ff6b45");
    QColor m_customTextColor = QStringLiteral("#f5f5f7");
    qreal m_opacity = 0.96;
    bool m_darkOutline = true;
    bool m_hoverToOpen = true;
    bool m_reserveSpace = true;
    int m_topGap = 26;
    bool m_hasTopPanel = false;
    bool m_alignTopPanel = false;
    bool m_hasCustomTopGap = false;

    double m_uiScale = 1.0;
    double m_fontScale = 1.0;
    QString m_fontFamily;
    int m_clock24Hour = -1;
    bool m_clockShowSeconds = false;
    QString m_datePattern;
    QString m_themeId = QStringLiteral("obsidian");
    QString m_shapeStyle = QStringLiteral("pill");
    bool m_pinnedOpen = false;
    bool m_blurEnabled = false;
    bool m_glassTexture = false;
    bool m_hoverOnlyMode = false;
    QString m_animationStyle = QStringLiteral("default");
    double m_animationSpeed = 1.0;
    int m_targetFps = 0;
    bool m_allowNotificationServerFallback = false;

    bool m_hudEnabled = true;
    bool m_timerEnabled = true;
    bool m_systemAlertsEnabled = true;
    bool m_trayEnabled = true;
    int m_trayDirection = 0;
    bool m_notificationsEnabled = true;
    int m_notificationDirection = 0;
    bool m_disableNotificationPopups = false;

    KConfigWatcher::Ptr m_plasmaWatcher;
    KConfigWatcher::Ptr m_selfWatcher;
};
