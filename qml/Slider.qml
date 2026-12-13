import QtQuick

// Minimal flat slider (no QQC2 styling overhead) for the volume control.
Item {
    id: root

    property real from: 0
    property real to: 100
    property real value: 0
    property real stepSize: 1
    property real wheelStep: 5
    property color accentColor: "white"
    property color textColor: "white"

    readonly property bool pressed: mouseArea.pressed
    signal moved

    implicitHeight: 22
    implicitWidth: 120

    Rectangle {
        id: track
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 4
        radius: 2
        color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.22)
    }

    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(height, track.width * ratio())
        height: 4
        radius: 2
        color: root.accentColor
    }

    Rectangle {
        id: handle
        anchors.verticalCenter: parent.verticalCenter
        x: Math.max(0, Math.min(parent.width - width, track.width * ratio() - width / 2))
        width: 12
        height: 12
        radius: 6
        color: root.textColor
        visible: mouseArea.containsMouse || mouseArea.pressed
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        anchors.topMargin: -6
        anchors.bottomMargin: -6
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPressed: mouse => setFromX(mouse.x)
        onPositionChanged: mouse => { if (pressed) setFromX(mouse.x); }
        onWheel: wheel => {
            const dy = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.pixelDelta.y;
            if (dy === 0) {
                return;
            }
            const step = root.wheelStep > 0 ? root.wheelStep : Math.max(1, root.stepSize);
            const next = Math.max(root.from, Math.min(root.to, root.value + (dy > 0 ? step : -step)));
            if (next !== root.value) {
                root.value = next;
                root.moved();
            }
            wheel.accepted = true;
        }
    }

    function ratio() {
        return root.to > root.from ? Math.max(0, Math.min(1, (root.value - root.from) / (root.to - root.from))) : 0;
    }

    function setFromX(x) {
        const r = Math.max(0, Math.min(1, x / width));
        let v = root.from + r * (root.to - root.from);
        if (root.stepSize > 0) {
            v = Math.round(v / root.stepSize) * root.stepSize;
        }
        root.value = v;
        root.moved();
    }
}
