import QtQuick
import QtQuick.Window
import org.kde.kirigami as Kirigami
import org.kde.layershell as LayerShell
import org.kde.dynamicisland 1.0

Window {
    id: win

    // ---------- geometry ----------
    // Widths include the outward-flaring concave waterdrop ears on both sides.
    readonly property int collapsedWidth: 264
    readonly property int collapsedHeight: 34
    readonly property int alertCollapsedWidth: 304
    readonly property int expandedWidth: 468
    readonly property int expandedHeight: 148

    // Fixed surface padding gives room for liquid overshoot and drop shadow
    // without resizing the Wayland layer-shell surface during animations.
    readonly property int windowPadX: 18
    readonly property int windowPadBottom: 18

    property bool expanded: false
    property bool pointerHovering: false
    // The hover feedback is independent of "open on hover": hovering always
    // gives the collapsed pill a small springy bounce so it feels alive, but
    // the island only opens on hover when hoverToOpen is enabled (a click
    // still opens it either way).
    property real hoverSwell: (!expanded && pointerHovering) ? 1.0 : 0.0

    // Section 3 transient HUD & System Alert state
    property bool hudActive: false
    property string hudIcon: ""
    property int hudPercent: 0
    property bool hudMuted: false

    property bool alertActive: false
    property string alertIcon: ""
    property string alertText: ""
    property color alertAccent: accentColor

    Behavior on hoverSwell {
        NumberAnimation {
            duration: 300
            easing.type: Easing.OutBack
            easing.overshoot: 1.6
        }
    }

    width: expandedWidth + windowPadX * 2
    height: expandedHeight + windowPadBottom

    visible: true
    color: "transparent"
    flags: Qt.FramelessWindowHint

    // ---------- layer shell: standalone top-centre overlay ----------
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop
    LayerShell.Window.exclusionZone: {
        if (config.hasTopPanel && !config.alignTopPanel) {
            return -1;
        }
        return (config.reserveSpace && config.topGap > 0) ? config.topGap : -1;
    }
    LayerShell.Window.screen: screenInfo.primaryScreen
    LayerShell.Window.wantsToBeOnActiveScreen: false
    LayerShell.Window.keyboardInteractivity: (win.expanded && expandedView.needsKeyboard)
        ? LayerShell.Window.KeyboardInteractivityOnDemand
        : LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "dynamic-island"

    // ---------- data ----------
    MprisController { id: mpris }
    SessionController { id: session }
    VolumeMonitor {
        id: volumeMonitor
        onVolumeHud: (vol, muted, icon) => {
            if (config.hudEnabled && !win.expanded) {
                win.hudIcon = icon;
                win.hudPercent = vol;
                win.hudMuted = muted;
                win.hudActive = true;
                hudTimer.restart();
            }
        }
    }
    BrightnessMonitor {
        id: brightnessMonitor
        onBrightnessHud: (percent, icon) => {
            if (config.hudEnabled && !win.expanded) {
                win.hudIcon = icon;
                win.hudPercent = percent;
                win.hudMuted = false;
                win.hudActive = true;
                hudTimer.restart();
            }
        }
    }
    AudioMonitor {
        id: audioMonitor
        active: mpris.playing
    }
    SystemMonitor {
        id: systemMonitor
        enabled: config.systemAlertsEnabled
        onAlertTriggered: (icon, text, accentHex) => {
            if (config.systemAlertsEnabled) {
                win.alertIcon = icon;
                win.alertText = text;
                win.alertAccent = accentHex;
                win.alertActive = true;
                alertTimer.restart();
                win.updateInputMask();
            }
        }
    }
    IslandScreen { id: screenInfo }
    IslandConfig { id: config }
    WallpaperColor { id: wallpaper }

    // ---------- Quick Timer model ----------
    QtObject {
        id: quickTimer
        property int totalSeconds: 300
        property int remainingSeconds: 300
        property bool running: false
        readonly property string formatted: {
            const m = Math.floor(remainingSeconds / 60);
            const s = remainingSeconds % 60;
            return (m < 10 ? "0" + m : "" + m) + ":" + (s < 10 ? "0" + s : "" + s);
        }

        function setMinutes(mins) {
            running = false;
            totalSeconds = Math.max(60, mins * 60);
            remainingSeconds = totalSeconds;
        }
        function adjustSeconds(delta) {
            const next = Math.max(0, Math.min(5400, remainingSeconds + delta));
            remainingSeconds = next;
            if (!running) {
                totalSeconds = Math.max(60, next);
            }
        }
        function toggle() {
            if (remainingSeconds <= 0) {
                remainingSeconds = totalSeconds;
            }
            running = !running;
        }
        function reset() {
            running = false;
            remainingSeconds = totalSeconds;
        }
    }

    Timer {
        interval: 1000
        running: quickTimer.running && config.timerEnabled
        repeat: true
        onTriggered: {
            if (quickTimer.remainingSeconds > 1) {
                quickTimer.remainingSeconds -= 1;
            } else {
                quickTimer.remainingSeconds = 0;
                quickTimer.running = false;
                systemMonitor.sendNotification(qsTr("Timer Finished"), qsTr("Your Dynamic Island countdown ended."));
                if (config.systemAlertsEnabled) {
                    win.alertIcon = "chronometer";
                    win.alertText = qsTr("Timer Done");
                    win.alertAccent = win.accentColor;
                    win.alertActive = true;
                    alertTimer.restart();
                    win.updateInputMask();
                }
            }
        }
    }

    Connections {
        target: config
        function onActivitiesChanged() {
            if (!config.hudEnabled) {
                win.hudActive = false;
                hudTimer.stop();
            }
            if (!config.systemAlertsEnabled) {
                win.alertActive = false;
                alertTimer.stop();
                win.updateInputMask();
            }
            if (!config.timerEnabled) {
                quickTimer.running = false;
            }
        }
    }

    Timer {
        id: hudTimer
        interval: 1600
        repeat: false
        onTriggered: win.hudActive = false
    }

    Timer {
        id: alertTimer
        interval: 2800
        repeat: false
        onTriggered: {
            win.alertActive = false;
            win.updateInputMask();
        }
    }

    // ---------- colors ----------
    readonly property color defaultNotchColor: "#050507"
    readonly property color schemeAccent: Kirigami.Theme.highlightColor

    property color baseColor: {
        if (config.colorMode === 1) {
            return wallpaper.color.a > 0.001 ? wallpaper.color : defaultNotchColor;
        }
        if (config.colorMode === 2) {
            return config.customColor;
        }
        return defaultNotchColor;
    }

    property color textColor: {
        if (config.colorMode === 0) {
            return "#f5f5f7";
        }
        if (config.colorMode === 2) {
            return config.customTextColor;
        }
        const lum = baseColor.r * 0.299 + baseColor.g * 0.587 + baseColor.b * 0.114;
        return lum > 0.55 ? "#16161a" : "#f5f5f7";
    }

    property color accentColor: {
        if (config.colorMode === 1) {
            return wallpaper.accent.a > 0.001 ? wallpaper.accent : schemeAccent;
        }
        if (config.colorMode === 2) {
            return config.customAccent;
        }
        return (mpris.hasPlayer && mpris.artAccent.a > 0.001) ? mpris.artAccent : schemeAccent;
    }

    property color surfaceColor: Qt.rgba(
        baseColor.r,
        baseColor.g,
        baseColor.b,
        config.colorMode === 0 ? Math.max(0.96, config.opacity) : config.opacity
    )

    property color rimGlowColor: {
        if (win.alertActive) {
            return Qt.rgba(win.alertAccent.r, win.alertAccent.g, win.alertAccent.b, 0.35);
        }
        if (config.colorMode === 0 && !config.darkOutline) {
            return Qt.rgba(0, 0, 0, 0);
        }
        if (mpris.playing && mpris.artAccent.a > 0.001 && config.colorMode === 0) {
            return Qt.rgba(mpris.artAccent.r, mpris.artAccent.g, mpris.artAccent.b, 0.28);
        }
        return Qt.rgba(win.textColor.r, win.textColor.g, win.textColor.b, 0.09);
    }

    Behavior on rimGlowColor { ColorAnimation { duration: 350 } }

    readonly property int activeCollapsedWidth: win.alertActive
        ? win.alertCollapsedWidth
        : win.collapsedWidth

    function updateInputMask() {
        if (win.expanded || collapseTransition.running) {
            const mx = Math.round((win.width - expandedWidth) / 2) - 4;
            screenInfo.setInputMask(win, mx, 0, expandedWidth + 8, expandedHeight + 6);
        } else {
            const mx = Math.round((win.width - activeCollapsedWidth) / 2) - 6;
            screenInfo.setInputMask(win, mx, 0, activeCollapsedWidth + 12, collapsedHeight + 6);
        }
    }

    Component.onCompleted: updateInputMask()
    onExpandedChanged: {
        if (expanded) {
            hoverTimer.stop();
            pointerHovering = false;
            hudActive = false;
            hudTimer.stop();
        } else {
            hoverCollapseTimer.stop();
        }
        updateInputMask();
    }

    Connections {
        target: config
        function onHoverToOpenChanged() {
            if (!config.hoverToOpen) {
                hoverTimer.stop();
                hoverCollapseTimer.stop();
            } else {
                win.updateHoverCollapse();
            }
        }
    }

    function updateHoverCollapse() {
        if (!win.expanded || !config.hoverToOpen) {
            hoverCollapseTimer.stop();
            return;
        }
        if (shellHover.hovered || expandedView.interacting) {
            hoverCollapseTimer.stop();
        } else {
            hoverCollapseTimer.restart();
        }
    }

    // ---------- open / close behaviour ----------
    Timer {
        id: hoverTimer
        interval: 210
        repeat: false
        onTriggered: win.expanded = true
    }

    Timer {
        id: hoverCollapseTimer
        interval: 140
        repeat: false
        onTriggered: {
            if (win.expanded && config.hoverToOpen && !shellHover.hovered && !expandedView.interacting) {
                win.expanded = false;
            }
        }
    }

    // Catch clicks in the tiny shadow margin around the expanded island.
    MouseArea {
        anchors.fill: parent
        enabled: win.expanded
        onPressed: win.expanded = false
    }

    // ---------- single continuous morphing liquid notch ----------
    Item {
        id: islandShell

        anchors.horizontalCenter: parent.horizontalCenter
        y: 0

        property real visualWidth: win.collapsedWidth
        property real visualHeight: win.collapsedHeight
        property real earRadius: 11
        property real bottomRadius: 14

        property real collapsedOpacity: 1.0
        property real collapsedScale: 1.0
        property real expandedOpacity: 0.0
        property real expandedScale: 0.90
        property real expandedOffsetY: -10

        // Smooth width changes coming from alert pill swaps...
        property real restWidth: win.activeCollapsedWidth
        Behavior on restWidth { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

        // ...while the hover bounce is layered on top so it keeps its spring.
        property real targetCollapsedWidth: islandShell.restWidth + 8 * Math.max(0, win.hoverSwell)

        width: visualWidth
        height: visualHeight

        states: [
            State {
                name: "collapsed"
                when: !win.expanded
                PropertyChanges {
                    islandShell.visualWidth: islandShell.targetCollapsedWidth
                    islandShell.visualHeight: win.collapsedHeight + 3 * Math.max(0, win.hoverSwell)
                    islandShell.earRadius: 11
                    islandShell.bottomRadius: 14
                    islandShell.collapsedOpacity: 1.0
                    islandShell.collapsedScale: 1.0 + 0.015 * Math.max(0, win.hoverSwell)
                    islandShell.expandedOpacity: 0.0
                    islandShell.expandedScale: 0.90
                    islandShell.expandedOffsetY: -10
                }
            },
            State {
                name: "expanded"
                when: win.expanded
                PropertyChanges {
                    islandShell.visualWidth: win.expandedWidth
                    islandShell.visualHeight: win.expandedHeight
                    islandShell.earRadius: 16
                    islandShell.bottomRadius: 22
                    islandShell.collapsedOpacity: 0.0
                    islandShell.collapsedScale: 0.86
                    islandShell.expandedOpacity: 1.0
                    islandShell.expandedScale: 1.0
                    islandShell.expandedOffsetY: 0
                }
            }
        ]

        transitions: [
            Transition {
                id: openTransition
                from: "collapsed"
                to: "expanded"
                ParallelAnimation {
                    NumberAnimation {
                        target: islandShell
                        property: "visualWidth"
                        duration: 360
                        easing.type: Easing.OutBack
                        easing.overshoot: 0.55
                    }
                    NumberAnimation {
                        target: islandShell
                        property: "visualHeight"
                        duration: 400
                        easing.type: Easing.OutBack
                        easing.overshoot: 0.85
                    }
                    NumberAnimation {
                        target: islandShell
                        properties: "earRadius,bottomRadius"
                        duration: 320
                        easing.type: Easing.OutCubic
                    }
                    NumberAnimation {
                        target: islandShell
                        property: "collapsedOpacity"
                        duration: 100
                        easing.type: Easing.OutQuad
                    }
                    NumberAnimation {
                        target: islandShell
                        property: "collapsedScale"
                        duration: 140
                        easing.type: Easing.OutCubic
                    }
                    SequentialAnimation {
                        PauseAnimation { duration: 110 }
                        ParallelAnimation {
                            NumberAnimation {
                                target: islandShell
                                property: "expandedOpacity"
                                duration: 220
                                easing.type: Easing.OutCubic
                            }
                            NumberAnimation {
                                target: islandShell
                                properties: "expandedScale,expandedOffsetY"
                                duration: 270
                                easing.type: Easing.OutCubic
                            }
                        }
                    }
                }
            },
            Transition {
                id: collapseTransition
                from: "expanded"
                to: "collapsed"
                onRunningChanged: {
                    if (!running) {
                        win.updateInputMask();
                    }
                }
                ParallelAnimation {
                    NumberAnimation {
                        target: islandShell
                        property: "expandedOpacity"
                        duration: 110
                        easing.type: Easing.OutQuad
                    }
                    NumberAnimation {
                        target: islandShell
                        properties: "expandedScale,expandedOffsetY"
                        duration: 150
                        easing.type: Easing.InCubic
                    }
                    NumberAnimation {
                        target: islandShell
                        properties: "visualWidth,visualHeight,earRadius,bottomRadius"
                        duration: 270
                        easing.type: Easing.InOutCubic
                    }
                    SequentialAnimation {
                        PauseAnimation { duration: 105 }
                        ParallelAnimation {
                            NumberAnimation {
                                target: islandShell
                                property: "collapsedOpacity"
                                duration: 165
                                easing.type: Easing.OutCubic
                            }
                            NumberAnimation {
                                target: islandShell
                                property: "collapsedScale"
                                duration: 190
                                easing.type: Easing.OutCubic
                            }
                        }
                    }
                }
            }
        ]

        WaterdropShape {
            anchors.fill: parent
            fillColor: win.surfaceColor
            rimColor: win.rimGlowColor
            earRadius: islandShell.earRadius
            bottomRadius: islandShell.bottomRadius
        }

        // Track pointer exit across the whole open island without interfering
        // with child button clicks or slider drags.
        HoverHandler {
            id: shellHover
            enabled: win.expanded && config.hoverToOpen
            onHoveredChanged: win.updateHoverCollapse()
        }

        // Absorb clicks on the expanded surface itself so they do not bubble
        // to the background dismiss catcher.
        MouseArea {
            anchors.fill: parent
            anchors.leftMargin: islandShell.earRadius
            anchors.rightMargin: islandShell.earRadius
            enabled: win.expanded
        }

        CollapsedPill {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 0
            width: win.activeCollapsedWidth - 22
            height: win.collapsedHeight
            opacity: islandShell.collapsedOpacity
            scale: islandShell.collapsedScale
            transformOrigin: Item.Top
            visible: opacity > 0.01
            interactive: !win.expanded
            playing: mpris.playing
            artUrl: mpris.artUrl
            accentColor: win.accentColor
            textColor: win.textColor
            audioLevels: audioMonitor.levels
            audioReactive: audioMonitor.hasSignal
            hudActive: win.hudActive
            hudIcon: win.hudIcon
            hudPercent: win.hudPercent
            hudMuted: win.hudMuted
            alertActive: win.alertActive
            alertIcon: win.alertIcon
            alertText: win.alertText
            alertAccent: win.alertAccent
            timerActive: config.timerEnabled && quickTimer.running
            timerText: quickTimer.formatted
            onHovered: {
                win.pointerHovering = true;
                if (config.hoverToOpen) {
                    hoverTimer.restart();
                }
            }
            onHoverExited: {
                win.pointerHovering = false;
                hoverTimer.stop();
            }
            onClicked: win.expanded = true
            onPlayPauseClicked: mpris.playPause()
            onVolumeDelta: delta => volumeMonitor.setVolume(volumeMonitor.volume + delta)
        }

        ExpandedView {
            id: expandedView
            anchors.horizontalCenter: parent.horizontalCenter
            y: islandShell.expandedOffsetY
            width: win.expandedWidth - 32
            height: win.expandedHeight
            opacity: islandShell.expandedOpacity
            scale: islandShell.expandedScale
            transformOrigin: Item.Top
            visible: opacity > 0.01
            player: mpris
            volume: volumeMonitor
            session: session
            config: config
            timerModel: quickTimer
            textColor: win.textColor
            accentColor: win.accentColor
            onInteractingChanged: win.updateHoverCollapse()
            onSessionActionTriggered: win.expanded = false
            onCollapseRequested: win.expanded = false
        }
    }

    // Clicking anywhere outside the island dismisses it.
    Window {
        id: clickCatcher

        property bool armed: false

        visible: win.expanded
        color: "transparent"
        flags: Qt.FramelessWindowHint

        LayerShell.Window.layer: LayerShell.Window.LayerTop
        LayerShell.Window.anchors: LayerShell.Window.AnchorTop
            | LayerShell.Window.AnchorBottom
            | LayerShell.Window.AnchorLeft
            | LayerShell.Window.AnchorRight
        LayerShell.Window.exclusionZone: -1
        LayerShell.Window.screen: screenInfo.primaryScreen
        LayerShell.Window.wantsToBeOnActiveScreen: false
        LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
        LayerShell.Window.scope: "dynamic-island-catcher"

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
            onPressed: {
                if (clickCatcher.armed) {
                    win.expanded = false;
                }
            }
        }

        Timer {
            id: armTimer
            interval: 120
            repeat: false
            onTriggered: clickCatcher.armed = true
        }

        onVisibleChanged: {
            if (visible) {
                armed = false;
                armTimer.restart();
            }
        }
    }

    Shortcut {
        sequence: "Escape"
        enabled: win.expanded
        onActivated: win.expanded = false
    }
}
