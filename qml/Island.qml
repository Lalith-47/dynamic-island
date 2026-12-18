pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window
import QtQuick.Controls as QQC2
import org.kde.layershell as LayerShell
import org.kde.dynamicisland 1.0

// Windhawk v1.5.0 pixel-matched Dynamic Island shell for KDE Plasma 6 (Wayland).
Window {
    id: win
    objectName: "islandWindow"
    title: "Dynamic Island"
    color: "transparent"
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
    visible: !screenInfo.windowsSuspended

    // ---------- state ----------
    property bool expanded: false
    property int activePage: 0           // 0: Media, 1: Calendar, 2: Weather, 3: Hardware, 4: Game Bar
    property bool pinnedOpen: config.pinnedOpen !== undefined ? config.pinnedOpen : false
    property bool userHidden: false
    property bool hoverOnlyMode: false    // hidden until mouse moves to top hot-zone
    property bool glassTexture: false     // false = flat Windhawk material, true = specular glass sheen
    property int hoverMargin: 24          // Windhawk StripModeLayout::kHoverPadX = 24px (L/R)
    property int hoverBottomMargin: 14    // Windhawk StripModeLayout::kHoverPadY = 14px (bottom)
    property int traySection: -1          // retained for screenshot CLI compat
    property date nowDate: new Date()
    property real pageSlideOffset: 0      // bounce slide offset during tab switch
    property real pageBounceScale: 1.0    // bounce scale during tab switch
    property int scrollAccum: 0           // trackpad/wheel accumulator for deliberate 1-tab flips

    readonly property real uiScale: Theme.effectiveUiScale
    readonly property color bgBase: Theme.bgBottom
    readonly property color accent: mpris.hasPlayer && mpris.artAccent && mpris.artAccent.a > 0
        ? mpris.artAccent
        : Theme.accentDefault
    readonly property bool isLightTheme: Theme.isLight
    readonly property color borderCol: Theme.resolveColor(Theme.activeTheme.borderSubtle,
                                                          Theme.isLight ? "#D8DBE1" : "#1E1E22")
    readonly property string effectiveShape: config.shapeStyle || Theme.shapeStyle || "pill"
    readonly property string fontFam: Theme.fontFamily && Theme.fontFamily.length > 0
        ? Theme.fontFamily
        : "Noto Sans"

    // Surface logical size — ALL 5 expanded dashboards share the exact 380x184 footprint
    readonly property real targetW: win.expanded ? 380 : Math.max(186, idlePill.implicitWidth)
    readonly property real targetH: win.expanded ? 184 : 42
    readonly property int pad: ctxMenu.visible ? 12 : 0

    // Generous window height so scaled expanded card (e.g. uiScale=1.15) never clips bottom half
    width: Math.round(Math.max(targetW + pad * 2, ctxMenu.visible ? 560 : 0) * uiScale)
    height: Math.round(Math.max(targetH + pad * 2 + 24, ctxMenu.visible ? 420 : 0) * uiScale)

    // Layer-shell configuration
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
    LayerShell.Window.margins.top: (effectiveShape === "notch") ? 0 : Math.max(0, config.topGap)
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.wantsToBeOnActiveScreen: false
    LayerShell.Window.screen: screenInfo.primaryScreen
    LayerShell.Window.keyboardInteractivity: ctxMenu.visible
        ? LayerShell.Window.KeyboardInteractivityOnDemand
        : LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "dynamic-island"

    // ---------- backend controllers ----------
    MprisController { id: mpris }
    SessionController { id: session }
    VolumeMonitor { id: volumeMonitor }
    BrightnessMonitor { id: brightnessMonitor }
    AudioMonitor {
        id: audioMonitor
        active: mpris.playing && !screenInfo.windowsSuspended
    }
    SystemMonitor {
        id: systemMonitor
        enabled: config.systemAlertsEnabled
    }
    IslandScreen { id: screenInfo }
    FullscreenController { id: fullscreen }
    IslandConfig { id: config; objectName: "islandConfig" }
    WallpaperColor { id: wallpaper }
    NetworkController { id: network }
    BluetoothController { id: bluetooth }
    PowerController { id: power }
    NotificationController { id: notifications }
    JobProgressController { id: copyJob }
    AudioController { id: audio }
    StatusNotifierController { id: statusNotifier }

    HardwareMonitor {
        id: hardware
        active: win.expanded && (win.activePage === 3 || win.activePage === 4) && !screenInfo.windowsSuspended
    }
    PrivacyMonitor {
        id: privacy
        suspended: screenInfo.windowsSuspended
    }
    FileTrayController { id: fileTray }
    CalendarController { id: calendar }
    ClipboardController { id: clipboard }
    LiveActivityController { id: liveActivities }
    LyricsController {
        id: lyrics
        enabled: false
    }
    WeatherController {
        id: weather
    }
    QuickLookupController {
        id: quickLookup
        enabled: false
    }
    HotkeyController {
        id: hotkeys
        onToggleVisibleRequested: {
            win.userHidden = !win.userHidden;
        }
        onQuickLookupRequested: {
            win.userHidden = false;
            win.expanded = true;
            settingsWindow.show();
            settingsWindow.raise();
        }
    }

    SettingsWindow {
        id: settingsWindow
        config: config
        weather: weather
        lyrics: lyrics
        lookup: quickLookup
        glassTexture: win.glassTexture
        hoverOnlyMode: win.hoverOnlyMode
        onGlassTextureToggled: (enabled) => { win.glassTexture = enabled; }
        onHoverOnlyModeToggled: (enabled) => { win.hoverOnlyMode = enabled; }
    }

    // ---------- sync config -> Theme singleton ----------
    Binding { target: Theme; property: "themeId"; value: config.themeId; when: config.themeId !== undefined }
    Binding { target: Theme; property: "shapeStyle"; value: config.shapeStyle; when: config.shapeStyle !== undefined }
    Binding { target: Theme; property: "uiScale"; value: config.uiScale; when: config.uiScale !== undefined }
    Binding { target: Theme; property: "fontScale"; value: config.fontScale; when: config.fontScale !== undefined }
    Binding { target: Theme; property: "fontFamily"; value: config.fontFamily; when: config.fontFamily !== undefined }
    Binding { target: Theme; property: "clock24Hour"; value: config.clock24Hour; when: config.clock24Hour !== undefined }
    Binding { target: Theme; property: "clockShowSeconds"; value: config.clockShowSeconds; when: config.clockShowSeconds !== undefined }
    Binding { target: Theme; property: "datePattern"; value: config.datePattern; when: config.datePattern !== undefined }
    Binding { target: Theme; property: "animationStyle"; value: config.animationStyle; when: config.animationStyle !== undefined }
    Binding { target: Theme; property: "animationSpeed"; value: config.animationSpeed; when: config.animationSpeed !== undefined }

    // Clock update (parks completely when hidden/suspended!)
    Timer {
        interval: Theme.clockShowSeconds ? 1000 : 15000
        running: win.visible && !win.userHidden && !fullscreen.active
        repeat: true
        triggeredOnStart: true
        onTriggered: win.nowDate = new Date()
    }

    // Collapse with 250ms hysteresis so boundary jitter never flickers.
    // Re-entering cancels collapse immediately with zero jump.
    Timer {
        id: collapseTimer
        interval: 250
        repeat: false
        onTriggered: {
            if (!win.pinnedOpen && !shellHover.hovered && !ctxMenu.visible && !settingsWindow.visible) {
                win.expanded = false;
                maskShrinkTimer.restart();
            }
        }
    }

    // Delay shrinking the input mask until after the collapse animation finishes.
    Timer {
        id: maskShrinkTimer
        interval: 340
        repeat: false
        onTriggered: win.syncBlurRegion()
    }

    // Cooldown timer so one trackpad/mouse flick switches EXACTLY ONE tab
    Timer {
        id: scrollCooldown
        interval: 260
        repeat: false
        onTriggered: win.scrollAccum = 0
    }

    // Live KWin Wayland backdrop blur + Windhawk top-anchored stable hit region.
    // The island top edge stays anchored at y=0 (never jumps upward!), and expands downward.
    function syncBlurRegion() {
        const isHiddenHoverOnly = win.hoverOnlyMode && !shellHover.hovered && !win.expanded && !ctxMenu.visible && !settingsWindow.visible;
        const activeBlur = Boolean(config.blurEnabled) && win.expanded && !win.shouldHide && win.visible && !ctxMenu.visible;

        if (!activeBlur) {
            screenInfo.setBlurRegion(win, false, 0, 0, 0, 0, 0);
            if (ctxMenu.visible) {
                screenInfo.setInputMask(win, 0, 0, win.width, win.height);
            } else if (win.width > 0 && win.height > 0) {
                if (isHiddenHoverOnly) {
                    const hw = Math.round(200 * win.uiScale);
                    const hh = Math.round((4 + win.hoverBottomMargin) * win.uiScale);
                    screenInfo.setInputMask(win, Math.round((win.width - hw) * 0.5), 0, hw, hh);
                } else if (!win.expanded) {
                    // Minimized: only the bottom portion (+ extra bottom margin) triggers expand
                    const cw = Math.round((win.targetW + 8) * win.uiScale);
                    const hitH = Math.round((18 + win.hoverBottomMargin) * win.uiScale);
                    const cx = Math.max(0, Math.round((win.width - cw) * 0.5));
                    const cy = Math.max(0, Math.round((win.targetH - 18) * win.uiScale));
                    screenInfo.setInputMask(win, cx, cy, Math.min(win.width, cw), Math.min(win.height - cy, hitH));
                } else {
                    // Maximized: the entire expanded section is active on hover
                    const cw = Math.round((win.targetW + win.hoverMargin * 2) * win.uiScale);
                    const ch = Math.round((win.targetH + win.hoverBottomMargin) * win.uiScale);
                    const cx = Math.max(0, Math.round((win.width - cw) * 0.5));
                    screenInfo.setInputMask(win, cx, 0, Math.min(win.width, cw), Math.min(win.height, ch));
                }
            }
            return;
        }
        const cw = Math.round(shellRoot.width * win.uiScale);
        const ch = Math.round(shellRoot.height * win.uiScale);
        const cx = Math.round((win.width - cw) * 0.5);
        const rBase = win.effectiveShape === "notch" ? 16
            : (win.effectiveShape === "w11" ? 8
            : (win.effectiveShape === "plasma" ? 14 : Math.min(shellRoot.height * 0.5, 48)));
        const cr = Math.round(rBase * win.uiScale);
        screenInfo.setBlurRegion(win, true, cx, 0, cw, ch, cr);
    }

    Component.onCompleted: syncBlurRegion()
    onWidthChanged: syncBlurRegion()
    onHeightChanged: syncBlurRegion()
    onExpandedChanged: syncBlurRegion()
    onShouldHideChanged: syncBlurRegion()
    onEffectiveShapeChanged: syncBlurRegion()
    Connections {
        target: config
        function onBlurEnabledChanged() { win.syncBlurRegion(); }
    }

    function switchPageWithBounce(nextPage, direction) {
        if (nextPage === win.activePage) return;
        win.activePage = nextPage;
        win.pageSlideOffset = direction * 34;
        win.pageBounceScale = 0.94;
        tabBounceAnim.restart();
    }

    ParallelAnimation {
        id: tabBounceAnim
        NumberAnimation {
            target: win
            property: "pageSlideOffset"
            to: 0
            duration: 300
            easing.type: Easing.OutBack
            easing.overshoot: 1.25
        }
        NumberAnimation {
            target: win
            property: "pageBounceScale"
            to: 1.0
            duration: 300
            easing.type: Easing.OutBack
            easing.overshoot: 1.35
        }
    }

    // Fullscreen, hover-only, & user-hide handling (suspended while context menu/settings open!)
    readonly property bool shouldHide: !ctxMenu.visible && !settingsWindow.visible
        && (win.userHidden
            || (win.hoverOnlyMode && !shellHover.hovered && !win.expanded)
            || (fullscreen.active && !shellHover.hovered))

    function formatTimeSec(us) {
        const s = Math.max(0, Math.floor(us / 1000000));
        const m = Math.floor(s / 60);
        const r = s % 60;
        return m + ":" + (r < 10 ? "0" : "") + r;
    }

    function monthNameFor(m) {
        const names = ["January","February","March","April","May","June",
                       "July","August","September","October","November","December"];
        return names[Math.max(0, Math.min(11, m - 1))];
    }

    function weekdayNameFor(d) {
        const names = ["Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"];
        return names[Math.max(0, Math.min(6, d))];
    }

    // Full-window non-scaling hover tracker so moving to the bottom 50% of the
    // expanded card NEVER loses hover or collapses prematurely.
    HoverHandler {
        id: shellHover
        onHoveredChanged: {
            if (hovered) {
                collapseTimer.stop();
                maskShrinkTimer.stop();
                if (config.hoverToOpen) {
                    win.expanded = true;
                    win.syncBlurRegion();
                }
            } else if (!win.pinnedOpen && !ctxMenu.visible && !settingsWindow.visible) {
                collapseTimer.restart();
            }
        }
    }

    // ---------- main top-anchored scaled shell (expands cleanly DOWNWARD like Windhawk) ----------
    Item {
        id: shellRoot
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        transformOrigin: Item.Top
        width: win.targetW
        height: win.targetH
        scale: win.shouldHide ? 0.85 : (win.expanded ? win.uiScale : win.uiScale * 0.99)
        opacity: win.shouldHide ? 0.0 : 1.0

        Behavior on opacity { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
        Behavior on scale {
            NumberAnimation {
                duration: win.expanded ? 320 : 220
                easing.type: win.expanded ? Easing.OutBack : Easing.OutCubic
                easing.overshoot: 1.15
            }
        }
        Behavior on width {
            NumberAnimation {
                duration: win.expanded ? 320 : 230
                easing.type: win.expanded ? Easing.OutBack : Easing.OutCubic
                easing.overshoot: 1.10
            }
        }
        Behavior on height {
            NumberAnimation {
                duration: win.expanded ? 360 : 250
                easing.type: win.expanded ? Easing.OutBack : Easing.OutCubic
                easing.overshoot: 1.08
            }
        }

        // Scroll wheel switches dashboard tabs smoothly with cooldown + bounce animation
        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: (event) => {
                if (scrollCooldown.running) return;
                const raw = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x;
                if (raw === 0) return;
                win.scrollAccum += raw;
                if (Math.abs(win.scrollAccum) < 40) return;
                const dir = win.scrollAccum < 0 ? 1 : -1;
                win.scrollAccum = 0;
                scrollCooldown.restart();
                if (!win.expanded) {
                    win.expanded = true;
                    return;
                }
                const next = (win.activePage + dir + 5) % 5;
                win.switchPageWithBounce(next, dir);
            }
        }

        // Left click toggles/cycles; right click opens context menu
        TapHandler {
            acceptedButtons: Qt.LeftButton
            onTapped: {
                if (!win.expanded) {
                    win.expanded = true;
                }
            }
        }

        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: {
                collapseTimer.stop();
                ctxMenu.openMenu(Math.max(12, win.width * 0.5 - 110), 48);
            }
        }

        // ---------- Collapsed Idle Pill ----------
        ReferenceIdlePill {
            id: idlePill
            anchors.centerIn: parent
            visible: !win.expanded
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            timeText: calendar.hasUpcoming
                ? (calendar.upcomingTitle + " · " + calendar.upcomingCountdown)
                : Theme.formatTime(win.nowDate)
            tempText: (weather.enabled && weather.tempC.length > 0) ? (weather.tempC + "°") : "--°"
            privacyMode: privacy.cameraActive ? "camera" : (privacy.micActive ? "mic" : "")
            mediaPlaying: mpris.playing
            mediaTitle: mpris.title
            mediaArtUrl: mpris.artUrl
            mediaAccent: win.accent
            audioLevels: audioMonitor.levels
        }

        // ---------- Expanded Page 0: Media Player ----------
        ReferenceMediaCard {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 0
            anchors.horizontalCenterOffset: win.pageSlideOffset
            scale: win.pageBounceScale
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            trackTitle: mpris.title.length > 0 ? mpris.title : "Nothing playing"
            artistName: mpris.artist.length > 0 ? mpris.artist : "Start media playback"
            artUrl: mpris.artUrl
            mediaAccent: win.accent
            playing: mpris.playing
            audioLevels: audioMonitor.levels
            progress: mpris.progress
            elapsedText: mpris.formattedPosition || "0:00"
            remainingText: mpris.length > 0
                ? ("-" + win.formatTimeSec(Math.max(0, mpris.length - mpris.position)))
                : "0:00"
            onPlayPauseClicked: mpris.playPause()
            onPreviousClicked: mpris.previous()
            onNextClicked: mpris.next()
            onSeekRequested: (frac) => {
                if (mpris.canSeek && mpris.length > 0) {
                    mpris.seekTo(frac);
                }
            }
        }

        // ---------- Expanded Page 1: Calendar ----------
        ReferenceCalendarCard {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 1
            anchors.horizontalCenterOffset: win.pageSlideOffset
            scale: win.pageBounceScale
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            calAccent: Theme.accentDefault
            year: win.nowDate.getFullYear()
            month: win.nowDate.getMonth() + 1
            todayDay: win.nowDate.getDate()
            monthName: win.monthNameFor(win.nowDate.getMonth() + 1)
            weekdayName: win.weekdayNameFor(win.nowDate.getDay())
        }

        // ---------- Expanded Page 2: Weather ----------
        ReferenceWeatherCard {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 2
            anchors.horizontalCenterOffset: win.pageSlideOffset
            scale: win.pageBounceScale
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            weatherAccent: Theme.accentDefault
            cityName: weather.enabled
                ? (weather.locationName || weather.city || "Weather")
                : "Weather (Off)"
            tempText: weather.enabled && weather.tempC.length > 0 ? (weather.tempC + "°") : "--°"
            conditionText: weather.enabled
                ? (weather.loading ? "Updating…" : (weather.error.length > 0 ? weather.error : (weather.condition || "Loading…")))
                : "Click to enable (wttr.in)"
            windText: weather.enabled && weather.windKmph.length > 0 ? (weather.windKmph + " km/h") : "--"
            feelsLikeText: weather.enabled && weather.feelsLikeC.length > 0 ? (weather.feelsLikeC + "°") : "--°"
            humidityText: weather.enabled && weather.humidity.length > 0 ? (weather.humidity + "%") : "--"
            onEnableRequested: {
                weather.enabled = true;
                weather.refresh();
            }
        }

        // ---------- Expanded Page 3: Hardware Monitor ----------
        ReferenceHardwareCard {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 3
            anchors.horizontalCenterOffset: win.pageSlideOffset
            scale: win.pageBounceScale
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            baseAccent: Theme.accentDefault
            cpuPct: hardware.cpuPercent
            ramPct: hardware.ramPercent
            ramText: hardware.ramUsedGb.toFixed(1) + " / " + hardware.ramTotalGb.toFixed(1) + " GB"
            gpuPct: hardware.gpuBusyPercent >= 0 ? hardware.gpuBusyPercent : 0
            diskPct: hardware.diskPercent
            netUpText: (hardware.netTxKbps / 125.0).toFixed(1) + " Mbps"
            netDownText: (hardware.netRxKbps / 125.0).toFixed(1) + " Mbps"
        }

        // ---------- Expanded Page 4: Game Bar Strip ----------
        ReferenceGameBar {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 4
            anchors.horizontalCenterOffset: win.pageSlideOffset
            scale: win.pageBounceScale
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            baseAccent: Theme.accentDefault
            fpsValue: 60
            cpuPct: hardware.cpuPercent
            ramPct: hardware.ramPercent
            gpuPct: hardware.gpuBusyPercent >= 0 ? hardware.gpuBusyPercent : 0
            diskPct: hardware.diskPercent
        }
    }

    // ---------- In-Scene Persisted Context Menu (NO Wayland popup vanish!) ----------
    IslandContextMenu {
        id: ctxMenu
        anchors.fill: parent
        pinnedOpen: win.pinnedOpen
        activePage: win.activePage
        shapeStyle: win.effectiveShape
        themeId: config.themeId || "obsidian"
        bgOpacity: config.opacity
        isLight: win.isLightTheme
        fontFamily: win.fontFam
        lyricsCacheCount: lyrics.cacheCount
        lyricsCacheMb: lyrics.cacheBytes / (1024.0 * 1024.0)

        onHideIslandRequested: win.userHidden = true
        onTogglePinRequested: (pinned) => {
            win.pinnedOpen = pinned;
            config.pinnedOpen = pinned;
            if (pinned) win.expanded = true;
        }
        onDashboardSelected: (idx) => {
            win.activePage = idx;
            win.expanded = true;
        }
        onShapeStyleSelected: (shape) => {
            config.shapeStyle = shape;
        }
        onThemeSelected: (tid) => {
            config.themeId = tid;
        }
        onTransparencySelected: (op) => {
            config.opacity = op;
        }
        onClearLyricsCacheRequested: lyrics.clearCache()
        onSettingsRequested: {
            settingsWindow.show();
            settingsWindow.raise();
            settingsWindow.requestActivate();
        }
        onVisibleChanged: win.syncBlurRegion()
    }
}
