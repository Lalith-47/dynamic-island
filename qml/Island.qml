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
    property int traySection: -1         // retained for screenshot CLI compat
    property date nowDate: new Date()

    readonly property real uiScale: Theme.effectiveUiScale
    readonly property color bgBase: Theme.activeTheme.bgBottom
    readonly property color accent: mpris.hasPlayer && mpris.artAccent && mpris.artAccent.a > 0
        ? mpris.artAccent
        : Theme.activeTheme.accentDefault
    readonly property bool isLightTheme: Theme.activeTheme.isLight
    readonly property string effectiveShape: config.shapeStyle || Theme.shapeStyle || "pill"
    readonly property string fontFam: Theme.fontFamily && Theme.fontFamily.length > 0
        ? Theme.fontFamily
        : "Noto Sans"

    // Surface logical size
    readonly property real targetW: win.expanded
        ? (win.activePage === 4 ? 436 : 380)
        : Math.max(186, idlePill.implicitWidth)
    readonly property real targetH: win.expanded
        ? (win.activePage === 4 ? 67 : 184)
        : 42
    readonly property int pad: 12

    width: Math.round((targetW + pad * 2) * uiScale)
    height: Math.round((targetH + pad * 2) * uiScale)

    // Layer-shell configuration
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
    LayerShell.Window.margins.top: (effectiveShape === "notch") ? 0 : Math.max(0, config.topGap)
    LayerShell.Window.exclusionZone: -1
    LayerShell.Window.wantsToBeOnActiveScreen: false
    LayerShell.Window.screen: screenInfo.primaryScreen
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "dynamic-island"

    // ---------- backend controllers ----------
    MprisController { id: mpris }
    SessionController { id: session }
    VolumeMonitor { id: volumeMonitor }
    BrightnessMonitor { id: brightnessMonitor }
    AudioMonitor {
        id: audioMonitor
        active: mpris.playing && win.expanded && win.activePage === 0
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
        enabled: false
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

    // Auto-collapse timer after mouse leaves (if not pinned)
    Timer {
        id: collapseTimer
        interval: 380
        repeat: false
        onTriggered: {
            if (!win.pinnedOpen && !shellHover.hovered) {
                win.expanded = false;
            }
        }
    }

    // Fullscreen & user-hide handling
    readonly property bool shouldHide: win.userHidden || (fullscreen.active && !shellHover.hovered)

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

    // ---------- main scaled shell ----------
    Item {
        id: shellRoot
        anchors.centerIn: parent
        width: win.targetW
        height: win.targetH
        scale: win.shouldHide ? 0.85 : win.uiScale
        opacity: win.shouldHide ? 0.0 : 1.0

        Behavior on opacity { NumberAnimation { duration: Theme.durationFor(180) } }
        Behavior on scale { NumberAnimation { duration: Theme.durationFor(220); easing.type: Easing.OutCubic } }
        Behavior on width { NumberAnimation { duration: Theme.durationFor(260); easing.type: Theme.animationStyle === "bouncy" ? Easing.OutBack : (Theme.animationStyle === "snappy" ? Easing.OutQuint : Easing.OutCubic) } }
        Behavior on height { NumberAnimation { duration: Theme.durationFor(260); easing.type: Theme.animationStyle === "bouncy" ? Easing.OutBack : (Theme.animationStyle === "snappy" ? Easing.OutQuint : Easing.OutCubic) } }

        HoverHandler {
            id: shellHover
            onHoveredChanged: {
                if (hovered) {
                    collapseTimer.stop();
                    if (config.hoverToOpen) {
                        win.expanded = true;
                    }
                } else if (!win.pinnedOpen) {
                    collapseTimer.restart();
                }
            }
        }

        // Scroll wheel switches dashboard tabs smoothly
        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: (event) => {
                if (!win.expanded) {
                    win.expanded = true;
                    return;
                }
                const delta = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x;
                if (delta < 0) {
                    win.activePage = (win.activePage + 1) % 5;
                } else if (delta > 0) {
                    win.activePage = (win.activePage + 4) % 5;
                }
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
            onTapped: (eventPoint) => {
                ctxMenu.popup();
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
            shapeStyle: win.effectiveShape
            borderColor: Theme.activeTheme.borderSubtle || "#1E1E22"
            fontFamily: win.fontFam
            timeText: calendar.hasUpcoming
                ? (calendar.upcomingTitle + " · " + calendar.upcomingCountdown)
                : Theme.formatTime(win.nowDate)
            tempText: (weather.enabled && weather.tempC.length > 0) ? (weather.tempC + "°") : "--°"
            privacyMode: privacy.cameraActive ? "camera" : (privacy.micActive ? "mic" : "")
        }

        // ---------- Expanded Page 0: Media Player ----------
        ReferenceMediaCard {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 0
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            shapeStyle: win.effectiveShape
            borderColor: Theme.activeTheme.borderSubtle || "#1E1E22"
            fontFamily: win.fontFam
            trackTitle: mpris.title.length > 0 ? mpris.title : "Nothing playing"
            artistName: mpris.artist.length > 0 ? mpris.artist : "Start media playback"
            artUrl: mpris.artUrl
            mediaAccent: win.accent
            playing: mpris.playing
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
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            shapeStyle: win.effectiveShape
            borderColor: Theme.activeTheme.borderSubtle || "#1E1E22"
            fontFamily: win.fontFam
            calAccent: Theme.activeTheme.accentDefault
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
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            shapeStyle: win.effectiveShape
            borderColor: Theme.activeTheme.borderSubtle || "#1E1E22"
            fontFamily: win.fontFam
            weatherAccent: Theme.activeTheme.accentDefault
            cityName: weather.enabled
                ? (weather.locationName || weather.city || "Weather")
                : "Weather (Off)"
            tempText: weather.enabled && weather.tempC.length > 0 ? (weather.tempC + "°") : "--°"
            conditionText: weather.enabled
                ? (weather.condition || "Loading…")
                : "Enable in Settings"
            windText: weather.enabled && weather.windKmph.length > 0 ? (weather.windKmph + " km/h") : "--"
            feelsLikeText: weather.enabled && weather.feelsLikeC.length > 0 ? (weather.feelsLikeC + "°") : "--°"
            humidityText: weather.enabled && weather.humidity.length > 0 ? (weather.humidity + "%") : "--"
        }

        // ---------- Expanded Page 3: Hardware Monitor ----------
        ReferenceHardwareCard {
            anchors.centerIn: parent
            visible: win.expanded && win.activePage === 3
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            shapeStyle: win.effectiveShape
            borderColor: Theme.activeTheme.borderSubtle || "#1E1E22"
            fontFamily: win.fontFam
            baseAccent: Theme.activeTheme.accentDefault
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
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            shapeStyle: win.effectiveShape
            borderColor: Theme.activeTheme.borderSubtle || "#1E1E22"
            fontFamily: win.fontFam
            baseAccent: Theme.activeTheme.accentDefault
            fpsValue: 60
            cpuPct: hardware.cpuPercent
            ramPct: hardware.ramPercent
            gpuPct: hardware.gpuBusyPercent >= 0 ? hardware.gpuBusyPercent : 0
            diskPct: hardware.diskPercent
        }
    }

    // ---------- Persisted Right-Click Context Menu ----------
    QQC2.Menu {
        id: ctxMenu
        QQC2.MenuItem {
            text: win.pinnedOpen ? "Unpin Expanded" : "Pin Open"
            onTriggered: {
                win.pinnedOpen = !win.pinnedOpen;
                config.pinnedOpen = win.pinnedOpen;
                if (win.pinnedOpen) win.expanded = true;
            }
        }
        QQC2.MenuSeparator {}
        QQC2.Menu {
            title: "Dashboard"
            QQC2.MenuItem { text: "Media Player"; onTriggered: { win.activePage = 0; win.expanded = true; } }
            QQC2.MenuItem { text: "Calendar"; onTriggered: { win.activePage = 1; win.expanded = true; } }
            QQC2.MenuItem { text: "Weather"; onTriggered: { win.activePage = 2; win.expanded = true; } }
            QQC2.MenuItem { text: "Hardware Monitor"; onTriggered: { win.activePage = 3; win.expanded = true; } }
            QQC2.MenuItem { text: "Performance Strip"; onTriggered: { win.activePage = 4; win.expanded = true; } }
        }
        QQC2.Menu {
            title: "Shape Style"
            QQC2.MenuItem { text: "Pill (Default)"; onTriggered: config.shapeStyle = "pill" }
            QQC2.MenuItem { text: "Notch (Top Flush)"; onTriggered: config.shapeStyle = "notch" }
            QQC2.MenuItem { text: "Plasma (Rounded)"; onTriggered: config.shapeStyle = "plasma" }
        }
        QQC2.Menu {
            title: "Theme"
            QQC2.MenuItem { text: "Obsidian"; onTriggered: config.themeId = "obsidian" }
            QQC2.MenuItem { text: "Graphite"; onTriggered: config.themeId = "graphite" }
            QQC2.MenuItem { text: "Slate"; onTriggered: config.themeId = "slate" }
            QQC2.MenuItem { text: "Nord"; onTriggered: config.themeId = "nord" }
            QQC2.MenuItem { text: "Evergreen"; onTriggered: config.themeId = "evergreen" }
            QQC2.MenuItem { text: "Espresso"; onTriggered: config.themeId = "espresso" }
            QQC2.MenuItem { text: "Plum"; onTriggered: config.themeId = "plum" }
            QQC2.MenuItem { text: "Porcelain (Light)"; onTriggered: config.themeId = "porcelain" }
        }
        QQC2.MenuSeparator {}
        QQC2.MenuItem {
            text: "Settings…"
            onTriggered: {
                settingsWindow.show();
                settingsWindow.raise();
                settingsWindow.requestActivate();
            }
        }
        QQC2.MenuItem {
            text: "Hide Island (Ctrl+Alt+D)"
            onTriggered: win.userHidden = true
        }
    }
}
