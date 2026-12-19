pragma ComponentBehavior: Bound
import QtQuick

// In-scene QML context menu overlay for KDE Plasma 6 (Wayland).
// Avoids separate xdg_popup surfaces so KWin never dismisses it under
// LayerOverlay + KeyboardInteractivityNone.
Item {
    id: root
    objectName: "islandContextMenu"

    anchors.fill: parent
    visible: false
    focus: visible
    z: 999

    // ---------- state bindings (wired by Island.qml or tests) ----------
    property bool pinnedOpen: false
    property int activePage: 0
    property bool aiSectionVisible: false
    property string shapeStyle: "pill"
    property string themeId: "obsidian"
    property real bgOpacity: 0.96
    property bool showCollapsedLyrics: false
    property int lyricsCacheCount: 0
    property real lyricsCacheMb: 0.0

    // ---------- appearance tokens (standalone defaults; override from Theme) ----------
    property bool isLight: false
    property color panelColor: isLight ? Qt.rgba(0.97, 0.97, 0.98, 0.97) : Qt.rgba(0.06, 0.06, 0.08, 0.96)
    property color borderColor: isLight ? Qt.rgba(0, 0, 0, 0.14) : Qt.rgba(1, 1, 1, 0.12)
    property color hoverColor: isLight ? Qt.rgba(0, 0, 0, 0.07) : Qt.rgba(1, 1, 1, 0.10)
    property color separatorColor: isLight ? Qt.rgba(0, 0, 0, 0.10) : Qt.rgba(1, 1, 1, 0.09)
    property color textPrimary: isLight ? "#14161A" : "#F4F4F6"
    property color textSecondary: isLight ? "#5B6270" : "#9B9BA5"
    property color accentColor: isLight ? "#2563EB" : "#4CC9F0"
    property string fontFamily: "Noto Sans"

    // ---------- signals ----------
    signal hideIslandRequested()
    signal togglePinRequested(bool pinned)
    signal dashboardSelected(int page)
    signal shapeStyleSelected(string style)
    signal themeSelected(string id)
    signal transparencySelected(real opacity)
    signal toggleCollapsedLyricsRequested(bool enabled)
    signal focusTimerSelected(int minutes)
    signal clearLyricsCacheRequested()
    signal settingsRequested()
    signal closed()

    // ---------- internal state ----------
    property bool justOpened: false
    property point anchorPos: Qt.point(12, 12)
    property string activeSubmenuId: ""
    property string pendingSubmenuId: ""
    property real submenuAnchorY: 0
    readonly property int submenuGap: 6
    readonly property int menuWidth: 236
    readonly property int submenuWidth: 196
    readonly property int rowHeight: 30
    readonly property int panelPadding: 6

    readonly property var dashboardItems: root.aiSectionVisible
        ? [
            { label: "Media", value: 0 },
            { label: "Calendar", value: 1 },
            { label: "Weather", value: 2 },
            { label: "Hardware", value: 3 },
            { label: "AI Services", value: 4 }
        ]
        : [
            { label: "Media", value: 0 },
            { label: "Calendar", value: 1 },
            { label: "Weather", value: 2 },
            { label: "Hardware", value: 3 }
        ]

    readonly property var shapeItems: [
        { label: "Pill", value: "pill" },
        { label: "Notch", value: "notch" },
        { label: "Plasma", value: "plasma" }
    ]

    readonly property var themeItems: [
        { label: "Obsidian", value: "obsidian" },
        { label: "Graphite", value: "graphite" },
        { label: "Slate", value: "slate" },
        { label: "Nord", value: "nord" },
        { label: "Evergreen", value: "evergreen" },
        { label: "Espresso", value: "espresso" },
        { label: "Plum", value: "plum" },
        { label: "Porcelain", value: "porcelain" }
    ]

    readonly property var transparencyItems: [
        { label: "100%", value: 1.0 },
        { label: "96%", value: 0.96 },
        { label: "85%", value: 0.85 },
        { label: "72%", value: 0.72 },
        { label: "60%", value: 0.60 }
    ]

    readonly property var focusItems: [
        { label: "Pomodoro 25m", value: 25 },
        { label: "50m", value: 50 },
        { label: "5m", value: 5 },
        { label: "Stop", value: 0 }
    ]

    readonly property string lyricsCacheLabel: "Clear lyrics cache ("
        + root.lyricsCacheCount + " · " + root.lyricsCacheMb.toFixed(1) + " MB)"

    // ---------- public API ----------
    function openMenu(xPos, yPos) {
        const px = (xPos !== undefined && xPos !== null) ? xPos : 12;
        const py = (yPos !== undefined && yPos !== null) ? yPos : 12;
        root.anchorPos = Qt.point(px, py);
        root.activeSubmenuId = "";
        root.pendingSubmenuId = "";
        submenuOpenTimer.stop();
        submenuCloseTimer.stop();
        root.justOpened = true;
        root.visible = true;
        root.forceActiveFocus();
        armTimer.restart();
    }

    function closeMenu() {
        if (!root.visible) {
            return;
        }
        armTimer.stop();
        submenuOpenTimer.stop();
        submenuCloseTimer.stop();
        root.justOpened = false;
        root.activeSubmenuId = "";
        root.pendingSubmenuId = "";
        root.visible = false;
        root.closed();
    }

    function openSubmenuNow(submenuId, yOffset) {
        submenuCloseTimer.stop();
        submenuOpenTimer.stop();
        root.pendingSubmenuId = "";
        root.submenuAnchorY = yOffset;
        root.activeSubmenuId = submenuId;
    }

    function scheduleSubmenuOpen(submenuId, yOffset) {
        submenuCloseTimer.stop();
        if (root.activeSubmenuId === submenuId) {
            root.submenuAnchorY = yOffset;
            return;
        }
        root.pendingSubmenuId = submenuId;
        root.submenuAnchorY = yOffset;
        submenuOpenTimer.restart();
    }

    function scheduleSubmenuClose() {
        submenuOpenTimer.stop();
        root.pendingSubmenuId = "";
        if (root.activeSubmenuId.length > 0) {
            submenuCloseTimer.restart();
        }
    }

    function currentSubmenuItems() {
        if (root.activeSubmenuId === "dashboard") return root.dashboardItems;
        if (root.activeSubmenuId === "shape") return root.shapeItems;
        if (root.activeSubmenuId === "theme") return root.themeItems;
        if (root.activeSubmenuId === "transparency") return root.transparencyItems;
        if (root.activeSubmenuId === "focus") return root.focusItems;
        return [];
    }

    function isSubmenuItemChecked(itemValue) {
        if (root.activeSubmenuId === "dashboard") return root.activePage === itemValue;
        if (root.activeSubmenuId === "shape") return root.shapeStyle === itemValue;
        if (root.activeSubmenuId === "theme") return root.themeId === itemValue;
        if (root.activeSubmenuId === "transparency") return Math.abs(root.bgOpacity - itemValue) < 0.005;
        return false;
    }

    function activateSubmenuItem(itemValue) {
        if (root.activeSubmenuId === "dashboard") {
            root.activePage = itemValue;
            root.dashboardSelected(itemValue);
        } else if (root.activeSubmenuId === "shape") {
            root.shapeStyle = itemValue;
            root.shapeStyleSelected(itemValue);
        } else if (root.activeSubmenuId === "theme") {
            root.themeId = itemValue;
            root.themeSelected(itemValue);
        } else if (root.activeSubmenuId === "transparency") {
            root.bgOpacity = itemValue;
            root.transparencySelected(itemValue);
        } else if (root.activeSubmenuId === "focus") {
            root.focusTimerSelected(itemValue);
        }
        root.closeMenu();
    }

    // ---------- timers ----------
    // Ignores the trailing mouse-release event following the opening right-click.
    Timer {
        id: armTimer
        interval: 160
        repeat: false
        onTriggered: root.justOpened = false
    }

    // Hover-with-intent delay before switching/opening a submenu.
    Timer {
        id: submenuOpenTimer
        interval: 160
        repeat: false
        onTriggered: {
            if (root.pendingSubmenuId.length > 0) {
                root.activeSubmenuId = root.pendingSubmenuId;
                root.pendingSubmenuId = "";
            }
        }
    }

    // Generous grace period so pointer can comfortably cross to any submenu item.
    Timer {
        id: submenuCloseTimer
        interval: 700
        repeat: false
        onTriggered: root.activeSubmenuId = ""
    }

    // ---------- keyboard dismiss ----------
    Keys.onEscapePressed: (event) => {
        event.accepted = true;
        root.closeMenu();
    }

    // ---------- backdrop (click outside closes) ----------
    MouseArea {
        id: backdrop
        objectName: "menuBackdrop"
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        hoverEnabled: false
        onClicked: {
            if (!root.justOpened) {
                root.closeMenu();
            }
        }
    }

    // ---------- inline menu row component ----------
    component MenuRow: Rectangle {
        id: row
        property string label: ""
        property string shortcutText: ""
        property bool checked: false
        property bool checkable: false
        property bool hasSubmenu: false
        property bool activeHighlight: false
        property string submenuId: ""

        signal activated()

        width: menuCol.width
        height: root.rowHeight
        radius: 6
        color: (rowMouse.containsMouse || row.activeHighlight) ? root.hoverColor : "transparent"

        Row {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            spacing: 8

            Text {
                width: 14
                anchors.verticalCenter: parent.verticalCenter
                text: (row.checkable && row.checked) ? "✓" : ""
                color: root.accentColor
                font.family: root.fontFamily
                font.pixelSize: 12
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
            }

            Text {
                id: labelText
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width - 14 - 8 - (rightHint.visible ? rightHint.implicitWidth + 8 : 0)
                text: row.label
                color: root.textPrimary
                font.family: root.fontFamily
                font.pixelSize: 12
                elide: Text.ElideRight
            }

            Text {
                id: rightHint
                anchors.verticalCenter: parent.verticalCenter
                visible: row.hasSubmenu || row.shortcutText.length > 0
                text: row.hasSubmenu ? "▸" : row.shortcutText
                color: root.textSecondary
                font.family: root.fontFamily
                font.pixelSize: row.hasSubmenu ? 12 : 10
            }
        }

        MouseArea {
            id: rowMouse
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton
            onEntered: {
                if (row.hasSubmenu) {
                    const pt = row.mapToItem(menuPanel, 0, 0);
                    root.scheduleSubmenuOpen(row.submenuId, pt.y);
                } else {
                    root.scheduleSubmenuClose();
                }
            }
            onReleased: {
                if (root.justOpened) {
                    return;
                }
                if (row.hasSubmenu) {
                    const pt = row.mapToItem(menuPanel, 0, 0);
                    root.openSubmenuNow(row.submenuId, pt.y);
                } else {
                    row.activated();
                }
            }
        }
    }

    component MenuDivider: Item {
        width: menuCol.width
        height: 9
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            height: 1
            color: root.separatorColor
        }
    }

    // ---------- main menu panel ----------
    Rectangle {
        id: menuPanel
        objectName: "menuPanel"
        width: root.menuWidth
        height: menuCol.implicitHeight + root.panelPadding * 2
        x: Math.max(4, Math.min(root.anchorPos.x, Math.max(4, root.width - width - 4)))
        y: Math.max(4, Math.min(root.anchorPos.y, Math.max(4, root.height - height - 4)))
        radius: 10
        color: root.panelColor
        border.color: root.borderColor
        border.width: 1

        // Swallow clicks inside panel background so they don't fall through to backdrop.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onEntered: submenuCloseTimer.stop()
        }

        Column {
            id: menuCol
            x: root.panelPadding
            y: root.panelPadding
            width: parent.width - root.panelPadding * 2
            spacing: 1

            MenuRow {
                objectName: "itemHideIsland"
                label: "Hide Island"
                shortcutText: "Ctrl+Alt+D"
                onActivated: {
                    root.closeMenu();
                    root.hideIslandRequested();
                }
            }

            MenuRow {
                objectName: "itemPinToggle"
                label: root.pinnedOpen ? "Unpin Expanded" : "Pin Expanded"
                checkable: true
                checked: root.pinnedOpen
                onActivated: {
                    const next = !root.pinnedOpen;
                    root.pinnedOpen = next;
                    root.closeMenu();
                    root.togglePinRequested(next);
                }
            }

            MenuDivider {}

            MenuRow {
                objectName: "itemDashboard"
                label: "Dashboard"
                hasSubmenu: true
                submenuId: "dashboard"
                activeHighlight: root.activeSubmenuId === "dashboard"
            }

            MenuRow {
                objectName: "itemShapeStyle"
                label: "Shape Style"
                hasSubmenu: true
                submenuId: "shape"
                activeHighlight: root.activeSubmenuId === "shape"
            }

            MenuRow {
                objectName: "itemTheme"
                label: "Theme"
                hasSubmenu: true
                submenuId: "theme"
                activeHighlight: root.activeSubmenuId === "theme"
            }

            MenuRow {
                objectName: "itemTransparency"
                label: "Transparency"
                hasSubmenu: true
                submenuId: "transparency"
                activeHighlight: root.activeSubmenuId === "transparency"
            }

            MenuDivider {}

            MenuRow {
                objectName: "itemCollapsedLyrics"
                label: "Show lyrics on collapsed island"
                checkable: true
                checked: root.showCollapsedLyrics
                onActivated: {
                    const next = !root.showCollapsedLyrics;
                    root.showCollapsedLyrics = next;
                    root.closeMenu();
                    root.toggleCollapsedLyricsRequested(next);
                }
            }

            MenuRow {
                objectName: "itemFocusTimer"
                label: "Focus Timer"
                hasSubmenu: true
                submenuId: "focus"
                activeHighlight: root.activeSubmenuId === "focus"
            }

            MenuDivider {}

            MenuRow {
                objectName: "itemClearLyricsCache"
                label: root.lyricsCacheLabel
                onActivated: {
                    root.closeMenu();
                    root.clearLyricsCacheRequested();
                }
            }

            MenuRow {
                objectName: "itemSettings"
                label: "Settings…"
                onActivated: {
                    root.closeMenu();
                    root.settingsRequested();
                }
            }
        }
    }

    // ---------- in-scene submenu panel (with hover-bridge support) ----------
    Rectangle {
        id: submenuPanel
        objectName: "submenuPanel"
        visible: root.activeSubmenuId.length > 0
        width: root.submenuWidth
        height: submenuCol.implicitHeight + root.panelPadding * 2

        readonly property bool fitsRight: (menuPanel.x + menuPanel.width + root.submenuGap + width) <= (root.width - 4)
        x: fitsRight
            ? (menuPanel.x + menuPanel.width + root.submenuGap)
            : Math.max(4, menuPanel.x - width - root.submenuGap)
        y: Math.max(4, Math.min(menuPanel.y + root.submenuAnchorY - root.panelPadding,
                                Math.max(4, root.height - height - 4)))
        radius: 10
        color: root.panelColor
        border.color: root.borderColor
        border.width: 1

        // Invisible hover bridge covering the gap between menuPanel and submenuPanel.
        MouseArea {
            id: gapBridge
            visible: submenuPanel.visible
            hoverEnabled: true
            acceptedButtons: Qt.NoButton
            width: root.submenuGap + 2
            height: Math.max(submenuPanel.height, root.rowHeight)
            x: submenuPanel.fitsRight ? -root.submenuGap - 1 : submenuPanel.width - 1
            y: 0
            onEntered: submenuCloseTimer.stop()
            onExited: {
                if (!submenuHover.containsMouse) {
                    submenuCloseTimer.restart();
                }
            }
        }

        MouseArea {
            id: submenuHover
            anchors.fill: parent
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onEntered: submenuCloseTimer.stop()
            onExited: {
                if (!gapBridge.containsMouse) {
                    submenuCloseTimer.restart();
                }
            }
        }

        Column {
            id: submenuCol
            x: root.panelPadding
            y: root.panelPadding
            width: parent.width - root.panelPadding * 2
            spacing: 1

            Repeater {
                id: submenuRepeater
                model: root.currentSubmenuItems()

                delegate: Rectangle {
                    id: subRow
                    required property var modelData
                    objectName: "subItem_" + root.activeSubmenuId + "_" + String(subRow.modelData.value)

                    width: submenuCol.width
                    height: root.rowHeight
                    radius: 6
                    color: subMouse.containsMouse ? root.hoverColor : "transparent"

                    readonly property bool isChecked: root.isSubmenuItemChecked(subRow.modelData.value)

                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 8
                        spacing: 8

                        Text {
                            width: 14
                            anchors.verticalCenter: parent.verticalCenter
                            text: subRow.isChecked ? "✓" : ""
                            color: root.accentColor
                            font.family: root.fontFamily
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                            horizontalAlignment: Text.AlignHCenter
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 22
                            text: String(subRow.modelData.label)
                            color: root.textPrimary
                            font.family: root.fontFamily
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }

                    MouseArea {
                        id: subMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton
                        onEntered: submenuCloseTimer.stop()
                        onReleased: {
                            if (!root.justOpened) {
                                root.activateSubmenuItem(subRow.modelData.value);
                            }
                        }
                    }
                }
            }
        }
    }
}
