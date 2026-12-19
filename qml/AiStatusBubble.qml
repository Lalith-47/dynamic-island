pragma ComponentBehavior: Bound
import QtQuick

// Detached circular status bubble (42x42) rendered beside the collapsed Dynamic Island pill
// for Antigravity, ChatGPT, and OpenCode.
//   busy     -> pulsing yellow dot (#FACC15)
//   finished -> solid green dot (#34C759)
IslandSurface {
    id: bubble

    property string serviceId: ""
    property string serviceName: ""
    property string logoUrl: ""
    property color serviceAccent: "#4CC9F0"
    property bool busy: false
    property bool finished: false
    property string fontFamily: "Noto Sans"
    property real pulsePhase: 0.0

    signal clicked()

    implicitWidth: 42
    implicitHeight: 42
    width: implicitWidth
    height: implicitHeight
    customRadius: 21
    showDots: false
    depthStrength: 0.085
    bloomStrength: busy ? 0.14 : (finished ? 0.12 : 0.06)
    accentColor: busy ? "#FACC15" : (finished ? "#34C759" : serviceAccent)

    Timer {
        interval: 60
        repeat: true
        running: bubble.visible && bubble.busy
        onTriggered: bubble.pulsePhase += 0.18
    }

    // Center service icon
    Item {
        anchors.centerIn: parent
        width: 22
        height: 22

        Image {
            id: iconImg
            anchors.fill: parent
            source: bubble.logoUrl
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: true
            smooth: true
            visible: bubble.logoUrl.length > 0 && status === Image.Ready
        }

        // OpenCode terminal glyph fallback (no system pixmap)
        Canvas {
            anchors.fill: parent
            visible: bubble.serviceId === "opencode" && !iconImg.visible
            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                const strokeCol = bubble.isLight ? "#18181B" : "#F4F4F5";
                ctx.strokeStyle = strokeCol;
                ctx.lineWidth = 2.1;
                ctx.lineCap = "round";
                ctx.lineJoin = "round";
                // Chevron '>'
                ctx.beginPath();
                ctx.moveTo(4, 6);
                ctx.lineTo(10.5, 11);
                ctx.lineTo(4, 16);
                ctx.stroke();
                // Underscore '_'
                ctx.beginPath();
                ctx.moveTo(12.5, 16);
                ctx.lineTo(18.5, 16);
                ctx.stroke();
            }
        }

        // SSH label icon for active SSH sessions
        Text {
            anchors.centerIn: parent
            visible: bubble.serviceId === "ssh" && !iconImg.visible
            text: "SSH"
            font.family: bubble.fontFamily
            font.pixelSize: 10
            font.weight: Font.Bold
            font.letterSpacing: 0.4
            color: bubble.isLight ? "#0284C7" : "#38BDF8"
        }

        // Generic initial letter fallback
        Text {
            anchors.centerIn: parent
            visible: bubble.serviceId !== "opencode" && bubble.serviceId !== "ssh" && !iconImg.visible
            text: bubble.serviceName.length > 0 ? bubble.serviceName.charAt(0).toUpperCase() : "A"
            font.family: bubble.fontFamily
            font.pixelSize: 13
            font.weight: Font.Bold
            color: bubble.serviceAccent
        }
    }

    // Subtle status dot halo when busy or finished
    Rectangle {
        visible: bubble.busy || bubble.finished
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 2
        anchors.bottomMargin: 2
        width: 13
        height: 13
        radius: 6.5
        color: bubble.busy ? "#FACC15" : "#34C759"
        opacity: bubble.busy
            ? (0.16 + 0.24 * Math.abs(Math.sin(bubble.pulsePhase)))
            : 0.22
    }

    // Primary status indicator dot: yellow when performing, green when finished
    Rectangle {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 4
        anchors.bottomMargin: 4
        width: 9
        height: 9
        radius: 4.5
        color: bubble.busy
            ? "#FACC15"
            : (bubble.finished ? "#34C759" : Qt.rgba(0.55, 0.58, 0.62, 0.65))
        border.width: 1.5
        border.color: bubble.baseColor
        opacity: bubble.busy
            ? (0.65 + 0.35 * Math.abs(Math.sin(bubble.pulsePhase)))
            : 1.0
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onTapped: bubble.clicked()
    }
}
