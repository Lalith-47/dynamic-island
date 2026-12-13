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
    readonly property int expandedWidth: 468
    readonly property int expandedHeight: 148

    // Fixed surface padding gives room for liquid overshoot and drop shadow
    // without resizing the Wayland layer-shell surface during animations.
    readonly property int windowPadX: 18
    readonly property int windowPadBottom: 18

    property bool expanded: false
    property bool pointerHovering: false
    property real hoverSwell: (!expanded && pointerHovering) ? 1.0 : 0.0

    Behavior on hoverSwell {
        NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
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
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.scope: "dynamic-island"

    // ---------- data ----------
    MprisController { id: mpris }
    SessionController { id: session }
    VolumeMonitor { id: volumeMonitor }
    IslandScreen { id: screenInfo }
    IslandConfig { id: config }
    WallpaperColor { id: wallpaper }

    // ---------- colors ----------
    readonly property color defaultNotchColor: "#050507"
    readonly property color schemeText: Kirigami.Theme.textColor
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
        return schemeAccent;
    }

    property color surfaceColor: Qt.rgba(
        baseColor.r,
        baseColor.g,
        baseColor.b,
        config.colorMode === 0 ? Math.max(0.96, config.opacity) : config.opacity
    )

    function updateInputMask() {
        if (win.expanded || collapseTransition.running) {
            const mx = Math.round((win.width - expandedWidth) / 2) - 4;
            screenInfo.setInputMask(win, mx, 0, expandedWidth + 8, expandedHeight + 6);
        } else {
            const mx = Math.round((win.width - collapsedWidth) / 2) - 6;
            screenInfo.setInputMask(win, mx, 0, collapsedWidth + 12, collapsedHeight + 6);
        }
    }

    Component.onCompleted: updateInputMask()
    onExpandedChanged: {
        if (expanded) {
            hoverTimer.stop();
            pointerHovering = false;
        } else {
            hoverCollapseTimer.stop();
        }
        updateInputMask();
    }

    function updateHoverCollapse() {
        if (!win.expanded) {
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
            if (win.expanded && !shellHover.hovered && !expandedView.interacting) {
                win.expanded = false;
            }
        }
    }

    // Catch clicks in the tiny shadow margin around the expanded island.
    MouseArea {
        anchors.fill: parent
        enabled: win.expanded
        onClicked: win.expanded = false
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

        width: visualWidth
        height: visualHeight

        states: [
            State {
                name: "collapsed"
                when: !win.expanded
                PropertyChanges {
                    islandShell.visualWidth: win.collapsedWidth + 8 * win.hoverSwell
                    islandShell.visualHeight: win.collapsedHeight + 3 * win.hoverSwell
                    islandShell.earRadius: 11
                    islandShell.bottomRadius: 14
                    islandShell.collapsedOpacity: 1.0
                    islandShell.collapsedScale: 1.0 + 0.015 * win.hoverSwell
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
            rimColor: Qt.rgba(win.textColor.r, win.textColor.g, win.textColor.b, 0.08)
            earRadius: islandShell.earRadius
            bottomRadius: islandShell.bottomRadius
        }

        // Track pointer exit across the whole open island (including child buttons/sliders)
        // without interfering with their click/drag handling.
        HoverHandler {
            id: shellHover
            enabled: win.expanded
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
            width: win.collapsedWidth - 22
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
            onHovered: {
                win.pointerHovering = true;
                if (typeof hoverToOpen === "undefined" || hoverToOpen) {
                    hoverTimer.restart();
                }
            }
            onHoverExited: {
                win.pointerHovering = false;
                hoverTimer.stop();
            }
            onClicked: win.expanded = true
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
            textColor: win.textColor
            accentColor: win.accentColor
            onInteractingChanged: win.updateHoverCollapse()
            onSessionActionTriggered: win.expanded = false
        }
    }

    // Clicking anywhere outside the island dismisses it. A transparent,
    // full-screen layer surface sits just below the island while expanded.
    Window {
        id: clickCatcher

        // Clicks are ignored for a moment after the surface appears, so the
        // click that opened the island cannot immediately dismiss it.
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
            onClicked: {
                if (clickCatcher.armed) {
                    win.expanded = false;
                }
            }
        }

        Timer {
            id: armTimer
            interval: 350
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

    // Escape also collapses when the island happens to hold focus.
    Shortcut {
        sequence: "Escape"
        enabled: win.expanded
        onActivated: win.expanded = false
    }
}
