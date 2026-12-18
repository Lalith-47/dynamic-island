pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window

Window {
    id: win

    required property var config
    property var weather: null
    property var lyrics: null
    property var lookup: null
    property bool glassTexture: false
    property bool hoverOnlyMode: false

    signal glassTextureToggled(bool enabled)
    signal hoverOnlyModeToggled(bool enabled)
    property var privacy: null
    property var hardware: null
    property var fileTray: null
    property var clipboard: null

    property int activeTab: 0
    readonly property var tabNames: ["Modules", "Themes", "Typography", "Shortcuts", "Position", "Animation"]
    readonly property var themeKeys: ["obsidian", "graphite", "slate", "nord", "evergreen", "espresso", "plum", "porcelain"]
    readonly property var shapeOptions: [
        { id: "pill", label: "Pill" },
        { id: "notch", label: "Notch" },
        { id: "plasma", label: "Plasma" }
    ]
    readonly property var animationPresets: [
        { id: "smooth", label: "Smooth" },
        { id: "default", label: "Default" },
        { id: "bouncy", label: "Bouncy" },
        { id: "snappy", label: "Snappy" }
    ]

    width: Theme.s(640)
    height: Theme.s(500)
    minimumWidth: Theme.s(540)
    minimumHeight: Theme.s(420)
    title: "Dynamic Island Settings"
    color: Theme.bgBottom

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Left sidebar tabs
        Rectangle {
            Layout.preferredWidth: Theme.s(154)
            Layout.fillHeight: true
            color: Theme.surfaceTint

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.s(12)
                spacing: Theme.s(4)

                Text {
                    Layout.fillWidth: true
                    Layout.bottomMargin: Theme.s(8)
                    text: "Settings"
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("title")
                    font.weight: Font.DemiBold
                }

                Repeater {
                    model: win.tabNames

                    Rectangle {
                        id: tabBtn
                        required property string modelData
                        required property int index
                        readonly property bool selected: win.activeTab === index

                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.max(Theme.s(32), tabLbl.implicitHeight + Theme.s(12))
                        radius: Theme.s(8)
                        color: selected
                               ? Qt.rgba(Theme.accentDefault.r, Theme.accentDefault.g, Theme.accentDefault.b, 0.2)
                               : (tabMouse.containsMouse ? Theme.surfaceTint : "transparent")
                        activeFocusOnTab: true

                        Keys.onReturnPressed: win.activeTab = index
                        Keys.onSpacePressed: win.activeTab = index

                        Text {
                            id: tabLbl
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.leftMargin: Theme.s(10)
                            text: tabBtn.modelData
                            color: tabBtn.selected ? Theme.textPrimary : Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("bodySmall")
                            font.weight: tabBtn.selected ? Font.DemiBold : Font.Normal
                        }

                        MouseArea {
                            id: tabMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: win.activeTab = tabBtn.index
                        }
                    }
                }

                Item {
                    Layout.fillHeight: true
                }
            }
        }

        // Right column: live island preview header + scrollable form area
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Live island preview header
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Theme.s(76)
                color: Theme.isLight ? Qt.rgba(0, 0, 0, 0.04) : Qt.rgba(1, 1, 1, 0.03)

                Rectangle {
                    id: previewPill
                    anchors.centerIn: parent
                    width: Theme.s(200)
                    height: Theme.s(36)
                    topLeftRadius: Theme.cornerRadiusTop(false, height)
                    topRightRadius: Theme.cornerRadiusTop(false, height)
                    bottomLeftRadius: Theme.cornerRadiusBottom(false, height)
                    bottomRightRadius: Theme.cornerRadiusBottom(false, height)
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Theme.bgTop }
                        GradientStop { position: 1.0; color: Theme.bgBottom }
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.s(12)
                        anchors.rightMargin: Theme.s(12)
                        spacing: Theme.s(8)

                        Rectangle {
                            Layout.preferredWidth: Theme.s(8)
                            Layout.preferredHeight: Theme.s(8)
                            radius: Theme.s(4)
                            color: Theme.accentDefault
                        }

                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: Theme.formatTime(new Date())
                            textFormat: Text.PlainText
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("clockCollapsed")
                            font.weight: Font.Medium
                        }

                        Text {
                            text: "● ●"
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontSize("caption")
                        }
                    }
                }
            }

            // Scrollable tab content
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth

                ColumnLayout {
                    width: parent.width - Theme.s(32)
                    x: Theme.s(16)
                    y: Theme.s(16)
                    spacing: Theme.s(12)

                    // ---- Tab 0: Modules & Privacy Disclosures ----
                    ColumnLayout {
                        visible: win.activeTab === 0
                        Layout.fillWidth: true
                        spacing: Theme.s(10)

                        Text {
                            text: "Modules"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("title")
                            font.weight: Font.DemiBold
                        }

                        Repeater {
                            model: [
                                { key: "hudEnabled", title: "HUD Flyouts", desc: "Volume and brightness level bar" },
                                { key: "timerEnabled", title: "Timer", desc: "Countdown timer module" },
                                { key: "systemAlertsEnabled", title: "System Alerts", desc: "Battery, charger, and Bluetooth alerts" },
                                { key: "trayEnabled", title: "System Tray", desc: "StatusNotifier items inside the island" },
                                { key: "notificationsEnabled", title: "Notifications", desc: "Passive D-Bus monitoring by default" }
                            ]

                            Rectangle {
                                id: modRow
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: modInner.implicitHeight + Theme.s(16)
                                radius: Theme.s(10)
                                color: Theme.surfaceTint

                                RowLayout {
                                    id: modInner
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: Theme.s(12)
                                    anchors.rightMargin: Theme.s(12)
                                    spacing: Theme.s(10)

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: Theme.s(1)

                                        Text {
                                            text: String(modRow.modelData.title)
                                            color: Theme.textPrimary
                                            font.family: Theme.fontFamily
                                            font.pixelSize: Theme.fontSize("body")
                                            font.weight: Font.Medium
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: String(modRow.modelData.desc)
                                            color: Theme.textSecondary
                                            font.family: Theme.fontFamily
                                            font.pixelSize: Theme.fontSize("caption")
                                            wrapMode: Text.WordWrap
                                        }
                                    }

                                    CheckBox {
                                        checked: Boolean(win.config && win.config[modRow.modelData.key])
                                        onToggled: {
                                            if (win.config) {
                                                win.config[modRow.modelData.key] = checked
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            Layout.topMargin: Theme.s(6)
                            text: "Opt-in Online Modules (OFF by default)"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("body")
                            font.weight: Font.DemiBold
                        }

                        Repeater {
                            model: [
                                { title: "Weather", desc: "Sends city or IP to wttr.in", target: win.weather },
                                { title: "Synced Lyrics", desc: "Sends track metadata to lrclib.net", target: win.lyrics },
                                { title: "Quick Lookup", desc: "Sends queries on Enter to Wiktionary / DictionaryAPI / Wikipedia", target: win.lookup }
                            ]

                            Rectangle {
                                id: onlineRow
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: onlineInner.implicitHeight + Theme.s(16)
                                radius: Theme.s(10)
                                color: Theme.surfaceTint

                                RowLayout {
                                    id: onlineInner
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: Theme.s(12)
                                    anchors.rightMargin: Theme.s(12)
                                    spacing: Theme.s(10)

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: Theme.s(1)

                                        Text {
                                            text: String(onlineRow.modelData.title)
                                            color: Theme.textPrimary
                                            font.family: Theme.fontFamily
                                            font.pixelSize: Theme.fontSize("body")
                                            font.weight: Font.Medium
                                        }

                                        Text {
                                            Layout.fillWidth: true
                                            text: String(onlineRow.modelData.desc)
                                            textFormat: Text.PlainText
                                            color: Theme.textSecondary
                                            font.family: Theme.fontFamily
                                            font.pixelSize: Theme.fontSize("caption")
                                            wrapMode: Text.WordWrap
                                        }
                                    }

                                    CheckBox {
                                        enabled: onlineRow.modelData.target !== null
                                        checked: Boolean(onlineRow.modelData.target && onlineRow.modelData.target.enabled)
                                        onToggled: {
                                            if (onlineRow.modelData.target) {
                                                onlineRow.modelData.target.enabled = checked
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // Weather city override & manual refresh
                        RowLayout {
                            Layout.fillWidth: true
                            visible: win.weather !== null
                            spacing: Theme.s(8)

                            TextField {
                                id: cityField
                                Layout.fillWidth: true
                                placeholderText: "Weather city (empty = auto by IP)"
                                text: win.weather ? win.weather.city : ""
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                                onAccepted: {
                                    if (win.weather) {
                                        win.weather.city = text.trim()
                                        if (win.weather.enabled) win.weather.refresh()
                                    }
                                }
                            }

                            Button {
                                text: "Save & Refresh"
                                onClicked: {
                                    if (win.weather) {
                                        win.weather.city = cityField.text.trim()
                                        win.weather.enabled = true
                                        win.weather.refresh()
                                    }
                                }
                            }
                        }
                    }

                    // ---- Tab 1: Themes & Shape ----
                    ColumnLayout {
                        visible: win.activeTab === 1
                        Layout.fillWidth: true
                        spacing: Theme.s(12)

                        Text {
                            text: "Themes"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("title")
                            font.weight: Font.DemiBold
                        }

                        Flow {
                            Layout.fillWidth: true
                            spacing: Theme.s(8)

                            Repeater {
                                model: win.themeKeys

                                Rectangle {
                                    id: themeChip
                                    required property string modelData
                                    readonly property var info: Theme.themeForId(modelData)
                                    readonly property bool selected: Theme.themeId === modelData

                                    width: chipRow.implicitWidth + Theme.s(20)
                                    height: Math.max(Theme.s(30), chipRow.implicitHeight + Theme.s(10))
                                    radius: Theme.s(10)
                                    color: selected
                                           ? Qt.rgba(Theme.accentDefault.r, Theme.accentDefault.g, Theme.accentDefault.b, 0.24)
                                           : Theme.surfaceTint

                                    RowLayout {
                                        id: chipRow
                                        anchors.centerIn: parent
                                        spacing: Theme.s(6)

                                        Rectangle {
                                            Layout.preferredWidth: Theme.s(12)
                                            Layout.preferredHeight: Theme.s(12)
                                            radius: Theme.s(6)
                                            color: Theme.resolveColor(themeChip.info.accentDefault, Theme.accentDefault)
                                        }

                                        Text {
                                            text: String(themeChip.info.label)
                                            color: Theme.textPrimary
                                            font.family: Theme.fontFamily
                                            font.pixelSize: Theme.fontSize("bodySmall")
                                            font.weight: themeChip.selected ? Font.DemiBold : Font.Normal
                                        }
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            if (win.config) {
                                                win.config.themeId = themeChip.modelData
                                            } else {
                                                Theme.themeId = themeChip.modelData
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            text: "Shape Style"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("body")
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.s(8)

                            Repeater {
                                model: win.shapeOptions

                                Rectangle {
                                    id: shapeBtn
                                    required property var modelData
                                    readonly property bool selected: Theme.shapeStyle === modelData.id

                                    Layout.fillWidth: true
                                    Layout.preferredHeight: Math.max(Theme.s(32), shapeLbl.implicitHeight + Theme.s(12))
                                    radius: Theme.s(10)
                                    color: selected ? Theme.accentDefault : Theme.surfaceTint

                                    Text {
                                        id: shapeLbl
                                        anchors.centerIn: parent
                                        text: String(shapeBtn.modelData.label)
                                        color: shapeBtn.selected ? (Theme.isLight ? "#FFFFFF" : "#0B0B0E") : Theme.textPrimary
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.fontSize("bodySmall")
                                        font.weight: shapeBtn.selected ? Font.DemiBold : Font.Normal
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            Theme.shapeStyle = shapeBtn.modelData.id
                                            if (win.config) {
                                                win.config.shapeStyle = shapeBtn.modelData.id
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            text: "Custom Hex Overrides (#RRGGBBAA)"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("body")
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.s(8)

                            TextField {
                                id: customBgField
                                Layout.fillWidth: true
                                placeholderText: "Background #0E0E11F5"
                                text: Theme.customBgTop
                                ToolTip.visible: hovered
                                ToolTip.text: "Enter #RRGGBB or #RRGGBBAA hex color"
                                onEditingFinished: {
                                    Theme.customBgTop = text
                                    if (win.config && typeof win.config.setCustomColorHex === "function") {
                                        win.config.setCustomColorHex(text)
                                    }
                                }
                            }

                            TextField {
                                id: customAccentField
                                Layout.fillWidth: true
                                placeholderText: "Accent #4CC9F0FF"
                                text: Theme.customAccent
                                ToolTip.visible: hovered
                                ToolTip.text: "Enter #RRGGBB or #RRGGBBAA accent color"
                                onEditingFinished: {
                                    Theme.customAccent = text
                                    if (win.config && typeof win.config.setCustomAccentHex === "function") {
                                        win.config.setCustomAccentHex(text)
                                    }
                                }
                            }
                        }
                    }

                    // ---- Tab 2: Typography & Clock ----
                    ColumnLayout {
                        visible: win.activeTab === 2
                        Layout.fillWidth: true
                        spacing: Theme.s(12)

                        Text {
                            text: "Typography & Clock"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("title")
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "UI Scale"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: Math.round(Theme.uiScale * 100) + "%"
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                        }

                        Slider {
                            id: uiScaleSlider
                            Layout.fillWidth: true
                            from: 0.8
                            to: 1.5
                            stepSize: 0.05
                            value: Theme.uiScale
                            onMoved: {
                                Theme.uiScale = value
                                if (win.config) {
                                    win.config.uiScale = value
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "Font Scale"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: Math.round(Theme.fontScale * 100) + "%"
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                        }

                        Slider {
                            id: fontScaleSlider
                            Layout.fillWidth: true
                            from: 0.8
                            to: 2.0
                            stepSize: 0.05
                            value: Theme.fontScale
                            onMoved: {
                                Theme.fontScale = value
                                if (win.config) {
                                    win.config.fontScale = value
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.s(8)

                            Text {
                                text: "Clock Format"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }

                            Item { Layout.fillWidth: true }

                            Repeater {
                                model: [
                                    { value: -1, label: "Auto" },
                                    { value: 0, label: "12h" },
                                    { value: 1, label: "24h" }
                                ]

                                Rectangle {
                                    id: clkBtn
                                    required property var modelData
                                    readonly property bool selected: Theme.clock24Hour === modelData.value

                                    width: clkLbl.implicitWidth + Theme.s(18)
                                    height: Math.max(Theme.s(26), clkLbl.implicitHeight + Theme.s(8))
                                    radius: height / 2
                                    color: selected ? Theme.accentDefault : Theme.surfaceTint

                                    Text {
                                        id: clkLbl
                                        anchors.centerIn: parent
                                        text: String(clkBtn.modelData.label)
                                        color: clkBtn.selected ? (Theme.isLight ? "#FFFFFF" : "#0B0B0E") : Theme.textPrimary
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.fontSize("caption")
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            Theme.clock24Hour = clkBtn.modelData.value
                                            if (win.config) {
                                                win.config.clock24Hour = clkBtn.modelData.value
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        CheckBox {
                            text: "Show seconds on clock"
                            checked: Theme.clockShowSeconds
                            onToggled: {
                                Theme.clockShowSeconds = checked
                                if (win.config) {
                                    win.config.clockShowSeconds = checked
                                }
                            }
                        }

                        TextField {
                            Layout.fillWidth: true
                            placeholderText: "Date pattern (empty = locale default, e.g. ddd MMM d)"
                            text: Theme.datePattern
                            onEditingFinished: {
                                Theme.datePattern = text
                                if (win.config) {
                                    win.config.datePattern = text
                                }
                            }
                        }
                    }

                    // ---- Tab 3: Shortcuts ----
                    ColumnLayout {
                        visible: win.activeTab === 3
                        Layout.fillWidth: true
                        spacing: Theme.s(12)

                        Text {
                            text: "Shortcuts"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("title")
                            font.weight: Font.DemiBold
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: warnCol.implicitHeight + Theme.s(20)
                            radius: Theme.s(12)
                            color: Qt.rgba(Theme.warning.r, Theme.warning.g, Theme.warning.b, 0.14)

                            ColumnLayout {
                                id: warnCol
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: Theme.s(12)
                                anchors.rightMargin: Theme.s(12)
                                spacing: Theme.s(4)

                                Text {
                                    text: "Hide / Show Island: Ctrl+Alt+D"
                                    color: Theme.textPrimary
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.fontSize("body")
                                    font.weight: Font.DemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: "Once hidden, this hotkey is the only way back."
                                    color: Theme.warning
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.fontSize("bodySmall")
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }
                    }

                    // ---- Tab 4: Position ----
                    ColumnLayout {
                        visible: win.activeTab === 4
                        Layout.fillWidth: true
                        spacing: Theme.s(12)

                        Text {
                            text: "Position"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("title")
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "Top Gap"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: (win.config ? win.config.topGap : 0) + " px"
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                        }

                        Slider {
                            Layout.fillWidth: true
                            from: 0
                            to: 64
                            stepSize: 1
                            value: win.config ? win.config.topGap : 8
                            onMoved: {
                                if (win.config) {
                                    win.config.topGap = Math.round(value)
                                }
                            }
                        }

                        CheckBox {
                            text: "Hover to open expanded view"
                            checked: Boolean(win.config && win.config.hoverToOpen)
                            onToggled: {
                                if (win.config) {
                                    win.config.hoverToOpen = checked
                                }
                            }
                        }

                        CheckBox {
                            text: "Pin expanded view open"
                            checked: Boolean(win.config && win.config.pinnedOpen)
                            onToggled: {
                                if (win.config) {
                                    win.config.pinnedOpen = checked
                                }
                            }
                        }

                        CheckBox {
                            text: "Enable compositor blur behind (KWin Wayland)"
                            checked: Boolean(win.config && win.config.blurEnabled)
                            onToggled: {
                                if (win.config) {
                                    win.config.blurEnabled = checked
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "Glass / Fog Opacity"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                                Layout.fillWidth: true
                            }
                            Text {
                                text: Math.round((win.config ? win.config.opacity : 0.96) * 100) + "%"
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                        }

                        Slider {
                            Layout.fillWidth: true
                            from: 0.30
                            to: 1.00
                            stepSize: 0.02
                            value: win.config ? win.config.opacity : 0.96
                            onMoved: {
                                if (win.config) {
                                    win.config.opacity = value
                                }
                            }
                        }

                        CheckBox {
                            text: "Glass texture (top specular highlight)"
                            checked: win.glassTexture
                            onToggled: win.glassTextureToggled(checked)
                        }

                        CheckBox {
                            text: "Sticky top edge (Notch — flush with screen top)"
                            checked: Boolean(win.config && win.config.shapeStyle === "notch")
                            onToggled: {
                                if (win.config) {
                                    win.config.shapeStyle = checked ? "notch" : "pill"
                                }
                            }
                        }

                        CheckBox {
                            text: "Hidden until mouse hovers top area (Peek on hover)"
                            checked: win.hoverOnlyMode
                            onToggled: win.hoverOnlyModeToggled(checked)
                        }
                    }

                    // ---- Tab 5: Animation ----
                    ColumnLayout {
                        visible: win.activeTab === 5
                        Layout.fillWidth: true
                        spacing: Theme.s(12)

                        Text {
                            text: "Animation"
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("title")
                            font.weight: Font.DemiBold
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Theme.s(8)

                            Repeater {
                                model: win.animationPresets

                                Rectangle {
                                    id: animBtn
                                    required property var modelData
                                    readonly property bool selected: Theme.animationStyle === modelData.id

                                    Layout.fillWidth: true
                                    Layout.preferredHeight: Math.max(Theme.s(30), animLbl.implicitHeight + Theme.s(10))
                                    radius: Theme.s(10)
                                    color: selected ? Theme.accentDefault : Theme.surfaceTint

                                    Text {
                                        id: animLbl
                                        anchors.centerIn: parent
                                        text: String(animBtn.modelData.label)
                                        color: animBtn.selected ? (Theme.isLight ? "#FFFFFF" : "#0B0B0E") : Theme.textPrimary
                                        font.family: Theme.fontFamily
                                        font.pixelSize: Theme.fontSize("bodySmall")
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            Theme.animationStyle = animBtn.modelData.id
                                            if (win.config) {
                                                win.config.animationStyle = animBtn.modelData.id
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "Animation Speed"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                            Item { Layout.fillWidth: true }
                            Text {
                                text: Theme.animationSpeed <= 0 ? "Instant (Reduced motion)" : (Theme.animationSpeed.toFixed(1) + "×")
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                            }
                        }

                        Slider {
                            Layout.fillWidth: true
                            from: 0.0
                            to: 2.0
                            stepSize: 0.1
                            value: Theme.animationSpeed
                            onMoved: {
                                Theme.animationSpeed = value
                                if (win.config) {
                                    win.config.animationSpeed = value
                                }
                            }
                        }
                    }

                    Item {
                        Layout.preferredHeight: Theme.s(16)
                    }
                }
            }
        }
    }
}
