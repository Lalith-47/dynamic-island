pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window

// Standalone demo window used by `--demo <state>` and `--demo-all`.
// Renders each state cleanly at 2x scale with mock data matching reference previews.
Window {
    id: win
    property string demoState: "media"
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: true

    readonly property real s: 2.0
    readonly property bool isPill: demoState === "idle" || demoState === "camera" || demoState === "mic"
    readonly property bool isBar: demoState === "gamebar"

    width: Math.round((isBar ? 436 : (isPill ? 210 : 380)) * s)
    height: Math.round((isBar ? 67 : (isPill ? 42 : 184)) * s)

    Item {
        id: scaler
        transformOrigin: Item.TopLeft
        scale: win.s
        width: win.width / win.s
        height: win.height / win.s

        ReferenceIdlePill {
            visible: win.isPill
            anchors.centerIn: parent
            timeText: "8:24 PM"
            tempText: "31°"
            privacyMode: win.demoState === "camera" ? "camera" : (win.demoState === "mic" ? "mic" : "")
        }

        ReferenceMediaCard {
            visible: win.demoState === "media"
            anchors.centerIn: parent
        }

        ReferenceCalendarCard {
            visible: win.demoState === "calendar"
            anchors.centerIn: parent
        }

        ReferenceWeatherCard {
            visible: win.demoState === "weather"
            anchors.centerIn: parent
        }

        ReferenceHardwareCard {
            visible: win.demoState === "hardware"
            anchors.centerIn: parent
        }

        ReferenceGameBar {
            visible: win.isBar
            anchors.centerIn: parent
        }
    }
}
