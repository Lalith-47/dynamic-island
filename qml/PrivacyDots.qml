pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls

Item {
    id: root

    property bool micActive: false
    property bool cameraActive: false
    property string micApp: ""
    property string cameraApp: ""
    property bool showTooltip: true

    readonly property bool anyActive: micActive || cameraActive
    readonly property string tooltipText: {
        const parts = []
        if (micActive) {
            parts.push(micApp.trim() !== "" ? ("Mic: " + micApp) : "Microphone in use")
        }
        if (cameraActive) {
            parts.push(cameraApp.trim() !== "" ? ("Camera: " + cameraApp) : "Camera in use")
        }
        return parts.join(" • ")
    }

    readonly property color micColor: "#F97316"
    readonly property color cameraColor: Theme.success

    visible: anyActive
    implicitWidth: dotsRow.implicitWidth
    implicitHeight: Math.max(Theme.s(12), dotsRow.implicitHeight)

    Row {
        id: dotsRow
        anchors.centerIn: parent
        spacing: Theme.s(5)

        Rectangle {
            id: micDot
            visible: root.micActive
            width: Theme.s(7)
            height: Theme.s(7)
            radius: width / 2
            color: root.micColor

            SequentialAnimation on opacity {
                running: root.micActive && root.visible && Theme.animationSpeed > 0
                loops: Animation.Infinite
                NumberAnimation {
                    from: 1.0
                    to: 0.35
                    duration: Theme.durationFor(900)
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 0.35
                    to: 1.0
                    duration: Theme.durationFor(900)
                    easing.type: Easing.InOutSine
                }
                onRunningChanged: {
                    if (!running) {
                        micDot.opacity = 1.0
                    }
                }
            }
        }

        Rectangle {
            id: camDot
            visible: root.cameraActive
            width: Theme.s(7)
            height: Theme.s(7)
            radius: width / 2
            color: root.cameraColor

            SequentialAnimation on opacity {
                running: root.cameraActive && root.visible && Theme.animationSpeed > 0
                loops: Animation.Infinite
                NumberAnimation {
                    from: 1.0
                    to: 0.35
                    duration: Theme.durationFor(900)
                    easing.type: Easing.InOutSine
                }
                NumberAnimation {
                    from: 0.35
                    to: 1.0
                    duration: Theme.durationFor(900)
                    easing.type: Easing.InOutSine
                }
                onRunningChanged: {
                    if (!running) {
                        camDot.opacity = 1.0
                    }
                }
            }
        }
    }

    HoverHandler {
        id: hoverHandler
    }

    ToolTip {
        visible: root.showTooltip && hoverHandler.hovered && root.tooltipText !== ""
        delay: 350
        contentItem: Text {
            text: root.tooltipText
            textFormat: Text.PlainText
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize("caption")
        }
        background: Rectangle {
            radius: Theme.s(6)
            color: Theme.bgTop
        }
    }
}
