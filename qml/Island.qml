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
    readonly property bool fullscreenHidden: fullscreen.active && !ctxMenu.visible && !settingsWindow.visible
    visible: !screenInfo.windowsSuspended && !win.fullscreenHidden

    // ---------- state ----------
    property bool expanded: false
    property int activePage: 0           // 0: Media, 1: Calendar, 2: Weather, 3: Hardware, 4: AI Services (when active)
    readonly property bool aiSectionVisible: aiMonitor.antigravityRunning
        || (aiMonitor.activeServices && aiMonitor.activeServices.length > 0)
    readonly property int pageCount: aiSectionVisible ? 5 : 4
    property bool pinnedOpen: config.pinnedOpen !== undefined ? config.pinnedOpen : false
    property bool userHidden: false
    property bool hoverOnlyMode: config.hoverOnlyMode !== undefined ? config.hoverOnlyMode : false
    property bool glassTexture: config.glassTexture !== undefined ? config.glassTexture : false
    property bool stripMode: false        // Windhawk StripMode: only adds hover padding when enabled
    property int hoverMargin: 0           // Windhawk normal mode uses exact pillRect (0px extra)
    property int hoverBottomMargin: 0     // Windhawk normal mode uses exact pillRect (0px extra)
    property int traySection: -1          // retained for screenshot CLI compat
    property bool aiBannerActive: false   // true while showing AI task-completed expansion
    property string aiBannerTitle: ""
    property string aiBannerSubtitle: ""
    property string aiBannerKind: "antigravity"
    property string aiBannerLogoUrl: ""
    property bool wisprDismissed: false
    readonly property bool wisprActive: wispr.listening && !wisprDismissed
    readonly property int bubbleCount: aiMonitor.bubbleServices ? aiMonitor.bubbleServices.length : 0
    readonly property real bubbleGap: 8
    readonly property real bubbleSize: 42
    readonly property real bubbleStripW: bubbleCount > 0
        ? (bubbleGap + bubbleCount * bubbleSize + (bubbleCount - 1) * bubbleGap)
        : 0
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

    // Surface logical size — collapsed matches the exact pill (+ detached AI bubbles),
    // Wispr Flow voice pill is 272x54, AI completion banner is 268x66, dashboards share 380x184.
    readonly property real targetW: win.wisprActive
        ? 272
        : (win.expanded ? (win.aiBannerActive ? 204 : 380) : (Math.ceil(idlePill.implicitWidth) + win.bubbleStripW))
    readonly property real targetH: win.wisprActive
        ? 54
        : (win.expanded ? (win.aiBannerActive ? 52 : 184) : 42)
    readonly property int pad: ctxMenu.visible ? 12 : 0

    // Exact top-anchored window size (no dead empty margin below the card)
    width: Math.round(Math.max(targetW + pad * 2, ctxMenu.visible ? 560 : 0) * uiScale)
    height: Math.round(Math.max(targetH + pad * 2, ctxMenu.visible ? 420 : 0) * uiScale)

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
        active: (mpris.playing || win.wisprActive) && !screenInfo.windowsSuspended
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
        active: win.expanded && win.activePage === 3 && !screenInfo.windowsSuspended
    }
    PrivacyMonitor {
        id: privacy
        suspended: screenInfo.windowsSuspended
    }
    ServiceActivityMonitor {
        id: aiMonitor
        suspended: screenInfo.windowsSuspended
        onAiTaskCompleted: (serviceId, serviceName, title, subtitle) => {
            if (win.wisprActive) return;
            win.aiBannerTitle = title || "Completed";
            win.aiBannerSubtitle = serviceName || subtitle;
            win.aiBannerKind = serviceId;
            win.aiBannerLogoUrl = serviceId === "chatgpt" ? aiMonitor.chatgptLogoUrl
                : (serviceId === "antigravity" ? aiMonitor.antigravityLogoUrl : "");
            win.aiBannerActive = true;
            win.activePage = 4;
            win.expanded = true;
            win.syncBlurRegion();
            aiBannerTimer.restart();
        }
        onStateChanged: {
            if (!win.aiSectionVisible && !win.aiBannerActive && win.activePage >= 4) {
                win.activePage = 0;
            }
        }
    }
    WisprFlowMonitor {
        id: wispr
        suspended: screenInfo.windowsSuspended
        onStateChanged: {
            if (wispr.listening) {
                win.wisprDismissed = false;
                collapseTimer.stop();
                maskShrinkTimer.stop();
                win.aiBannerActive = false;
                aiBannerTimer.stop();
                win.syncBlurRegion();
            } else {
                win.wisprDismissed = false;
                win.syncBlurRegion();
            }
        }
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
        onGlassTextureToggled: (enabled) => {
            win.glassTexture = enabled;
            config.glassTexture = enabled;
        }
        onHoverOnlyModeToggled: (enabled) => {
            win.hoverOnlyMode = enabled;
            config.hoverOnlyMode = enabled;
        }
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

    readonly property bool anyHover: shellHover.hovered || (win.expanded && win.activePage === 0 && mediaCard.containsHover)

    onAnyHoverChanged: {
        if (anyHover) {
            collapseTimer.stop();
            maskShrinkTimer.stop();
        } else if (win.expanded && !win.pinnedOpen && !ctxMenu.visible && !settingsWindow.visible && !win.aiBannerActive) {
            collapseTimer.restart();
        }
    }

    // Collapse 200ms after leaving the exact pill/card area completely
    Timer {
        id: collapseTimer
        interval: 200
        repeat: false
        onTriggered: {
            if (!win.pinnedOpen && !win.anyHover && !ctxMenu.visible && !settingsWindow.visible && !win.aiBannerActive) {
                win.expanded = false;
            }
        }
    }

    // Delay shrinking the input mask until after the collapse animation finishes
    // so Wayland never clips or oscillates the surface mid-collapse.
    Timer {
        id: maskShrinkTimer
        interval: 270
        repeat: false
        onTriggered: win.syncBlurRegion()
    }

    // Auto-dismiss transient AI task-completed banner after 1s
    Timer {
        id: aiBannerTimer
        interval: 1000
        repeat: false
        onTriggered: {
            win.aiBannerActive = false;
            if (!win.pinnedOpen && !win.anyHover && !ctxMenu.visible && !settingsWindow.visible) {
                win.expanded = false;
            }
            win.syncBlurRegion();
        }
    }

    // Cooldown timer so one trackpad/mouse flick switches EXACTLY ONE tab
    Timer {
        id: scrollCooldown
        interval: 260
        repeat: false
        onTriggered: win.scrollAccum = 0
    }

    // Live KWin Wayland backdrop blur + Windhawk pillRect hit region.
    // Normal mode matches Windhawk exactly: hoverRect == pillRect (entire collapsed pill
    // when minimized; entire expanded card when maximized). StripMode adds symmetric padding.
    function syncBlurRegion() {
        if (win.fullscreenHidden) {
            screenInfo.setBlurRegion(win, false, 0, 0, 0, 0, 0);
            return;
        }
        const isHiddenHoverOnly = win.hoverOnlyMode && !shellHover.hovered && !win.expanded && !win.wisprActive && !ctxMenu.visible && !settingsWindow.visible;
        const activeBlur = Boolean(config.blurEnabled) && !isHiddenHoverOnly && !win.shouldHide && win.visible && !ctxMenu.visible && !maskShrinkTimer.running;

        if (!activeBlur) {
            screenInfo.setBlurRegion(win, false, 0, 0, 0, 0, 0);
            if (ctxMenu.visible) {
                screenInfo.setInputMask(win, 0, 0, win.width, win.height);
            } else if (win.width > 0 && win.height > 0) {
                if (isHiddenHoverOnly) {
                    const hw = Math.round(240 * win.uiScale);
                    const hh = Math.round(12 * win.uiScale);
                    screenInfo.setInputMask(win, Math.max(0, Math.round((win.width - hw) * 0.5)), 0, Math.min(win.width, hw), Math.min(win.height, hh));
                } else if (!win.expanded && !win.wisprActive && !maskShrinkTimer.running) {
                    // Minimized: cover main pill + each detached bubble cleanly
                    const padX = win.stripMode ? 24 : win.hoverMargin;
                    const padY = win.stripMode ? 14 : win.hoverBottomMargin;
                    const cw = Math.round((win.targetW + padX * 2) * win.uiScale);
                    const ch = Math.round((win.targetH + padY) * win.uiScale);
                    const cx = Math.max(0, Math.round((win.width - cw) * 0.5));
                    screenInfo.setInputMask(win, cx, 0, Math.min(win.width, cw), Math.min(win.height, ch));
                } else {
                    // Maximized / Wispr active (or still collapsing): entire live/target card area stays active
                    const liveW = (win.expanded || win.wisprActive) ? win.targetW : Math.max(win.targetW, shellRoot.width);
                    const liveH = (win.expanded || win.wisprActive) ? win.targetH : Math.max(win.targetH, shellRoot.height);
                    const cw = Math.round((liveW + win.hoverMargin * 2) * win.uiScale);
                    const ch = Math.round((liveH + win.hoverBottomMargin) * win.uiScale);
                    const cx = Math.max(0, Math.round((win.width - cw) * 0.5));
                    screenInfo.setInputMask(win, cx, 0, Math.min(win.width, cw), Math.min(win.height, ch));
                }
            }
            return;
        }
        if (!win.expanded && !win.wisprActive && win.bubbleCount > 0) {
            const totalW = Math.ceil(idlePill.implicitWidth) + win.bubbleStripW;
            const startX = (win.width - totalW * win.uiScale) * 0.5;
            const pillW = Math.ceil(idlePill.implicitWidth);
            const pillH = 42;
            const pillR = win.effectiveShape === "notch" ? 16
                : (win.effectiveShape === "w11" ? 8
                : (win.effectiveShape === "plasma" ? 14 : 21));
            const rects = [{
                x: Math.round(startX),
                y: 0,
                width: Math.round(pillW * win.uiScale),
                height: Math.round(pillH * win.uiScale),
                radius: Math.round(pillR * win.uiScale)
            }];
            let bx = startX + (pillW + win.bubbleGap) * win.uiScale;
            for (let i = 0; i < win.bubbleCount; ++i) {
                rects.push({
                    x: Math.round(bx),
                    y: 0,
                    width: Math.round(win.bubbleSize * win.uiScale),
                    height: Math.round(win.bubbleSize * win.uiScale),
                    radius: Math.round(win.bubbleSize * 0.5 * win.uiScale)
                });
                bx += (win.bubbleSize + win.bubbleGap) * win.uiScale;
            }
            screenInfo.setMultiBlurRegion(win, true, rects);
            return;
        }
        const rawW = (win.expanded || win.wisprActive) ? win.targetW : idlePill.width;
        const rawH = (win.expanded || win.wisprActive) ? win.targetH : idlePill.height;
        const cw = Math.round(rawW * win.uiScale);
        const ch = Math.round(rawH * win.uiScale);
        const cx = Math.max(0, Math.round((win.width - cw) * 0.5));
        const rBase = win.effectiveShape === "notch" ? 16
            : (win.effectiveShape === "w11" ? 8
            : (win.effectiveShape === "plasma" ? 14 : Math.min(rawH * 0.5, 48)));
        const cr = Math.round(rBase * win.uiScale);
        screenInfo.setBlurRegion(win, true, cx, 0, cw, ch, cr);
    }

    Component.onCompleted: syncBlurRegion()
    onWidthChanged: syncBlurRegion()
    onHeightChanged: syncBlurRegion()
    onTargetWChanged: {
        if (!win.expanded && !maskShrinkTimer.running) {
            syncBlurRegion();
        }
    }
    onExpandedChanged: {
        if (win.expanded) {
            maskShrinkTimer.stop();
            syncBlurRegion();
        } else {
            maskShrinkTimer.restart();
        }
    }
    onBubbleCountChanged: syncBlurRegion()
    onWisprActiveChanged: syncBlurRegion()
    onAiBannerActiveChanged: syncBlurRegion()
    onShouldHideChanged: syncBlurRegion()
    onVisibleChanged: if (win.visible) syncBlurRegion()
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
            || fullscreen.active)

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
    Item {
        anchors.fill: parent

        HoverHandler {
            id: shellHover
            onHoveredChanged: {
                if (hovered && !fullscreen.active) {
                    collapseTimer.stop();
                    maskShrinkTimer.stop();
                    if (config.hoverToOpen) {
                        win.expanded = true;
                    }
                }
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
                const count = win.pageCount;
                const next = (win.activePage + dir + count) % count;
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

        // ---------- Collapsed Idle Pill + Detached AI Status Bubbles ----------
        Row {
            id: collapsedRow
            anchors.centerIn: parent
            spacing: win.bubbleGap
            visible: !win.expanded && !win.wisprActive

            ReferenceIdlePill {
                id: idlePill
                anchors.verticalCenter: parent.verticalCenter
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
                aiBusy: aiMonitor.antigravityBusy
                aiServiceName: aiMonitor.topServiceName
                aiServiceAccent: aiMonitor.topServiceAccent
                antigravityLogoUrl: aiMonitor.antigravityLogoUrl
            }

            Repeater {
                model: aiMonitor.bubbleServices
                delegate: AiStatusBubble {
                    required property var modelData
                    anchors.verticalCenter: parent.verticalCenter
                    baseColor: win.bgBase
                    bgOpacity: config.opacity
                    isLight: win.isLightTheme
                    glassTexture: win.glassTexture
                    borderColor: win.borderCol
                    fontFamily: win.fontFam
                    serviceId: modelData.id || ""
                    serviceName: modelData.name || ""
                    logoUrl: modelData.logoUrl || ""
                    serviceAccent: modelData.accent || "#4CC9F0"
                    busy: Boolean(modelData.busy)
                    finished: Boolean(modelData.finished)
                    onClicked: {
                        if (modelData.id !== "ssh" && win.aiSectionVisible) {
                            win.activePage = 4;
                            win.expanded = true;
                        }
                    }
                }
            }
        }

        // ---------- Wispr Flow Voice Capture Expansion ----------
        WisprFlowCard {
            id: wisprCard
            anchors.centerIn: parent
            visible: win.wisprActive
            baseColor: win.bgBase
            bgOpacity: config.opacity
            isLight: win.isLightTheme
            glassTexture: win.glassTexture
            shapeStyle: win.effectiveShape
            borderColor: win.borderCol
            fontFamily: win.fontFam
            logoUrl: wispr.logoUrl
            capturing: wispr.micCapturing || wispr.listening
            audioLevels: audioMonitor.levels
            onDismissRequested: {
                win.wisprDismissed = true;
                win.syncBlurRegion();
            }
        }

        // ---------- Expanded Page 0: Media Player ----------
        ReferenceMediaCard {
            id: mediaCard
            anchors.centerIn: parent
            visible: win.expanded && !win.wisprActive && win.activePage === 0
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
            tabCount: win.pageCount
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
            visible: win.expanded && !win.wisprActive && win.activePage === 1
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
            tabCount: win.pageCount
            weekdayName: win.weekdayNameFor(win.nowDate.getDay())
        }

        // ---------- Expanded Page 2: Weather ----------
        ReferenceWeatherCard {
            anchors.centerIn: parent
            visible: win.expanded && !win.wisprActive && win.activePage === 2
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
            tabCount: win.pageCount
            onEnableRequested: {
                weather.enabled = true;
                weather.refresh();
            }
        }

        // ---------- Expanded Page 3: Hardware Monitor ----------
        ReferenceHardwareCard {
            anchors.centerIn: parent
            visible: win.expanded && !win.wisprActive && win.activePage === 3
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
            tabCount: win.pageCount
            netDownText: (hardware.netRxKbps / 125.0).toFixed(1) + " Mbps"
        }

        // ---------- Expanded Page 4: AI Services & Antigravity (only when AI apps are running) ----------
        ReferenceActivityCard {
            anchors.centerIn: parent
            visible: win.expanded && !win.wisprActive && ((win.aiSectionVisible && win.activePage === 4) || win.aiBannerActive)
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
            tabCount: win.pageCount
            activeTab: 4
            bannerMode: win.aiBannerActive
            bannerTitle: win.aiBannerTitle || "Completed"
            bannerSubtitle: win.aiBannerSubtitle || "Antigravity"
            bannerKind: win.aiBannerKind
            bannerLogoUrl: win.aiBannerLogoUrl
            antigravityRunning: aiMonitor.antigravityRunning
            antigravityBusy: aiMonitor.antigravityBusy
            antigravityCpu: aiMonitor.antigravityCpu
            antigravityMemMb: aiMonitor.antigravityMemMb
            antigravityStatus: aiMonitor.antigravityStatus
            antigravityLogoUrl: aiMonitor.antigravityLogoUrl
            activeServices: aiMonitor.activeServices
            onDismissRequested: {
                aiBannerTimer.stop();
                win.aiBannerActive = false;
                if (!win.pinnedOpen && !shellHover.hovered) {
                    win.expanded = false;
                }
            }
        }
    }

    // ---------- In-Scene Persisted Context Menu (NO Wayland popup vanish!) ----------
    IslandContextMenu {
        id: ctxMenu
        anchors.fill: parent
        pinnedOpen: win.pinnedOpen
        activePage: win.activePage
        aiSectionVisible: win.aiSectionVisible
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
