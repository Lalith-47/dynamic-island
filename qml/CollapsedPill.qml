import QtQuick
import org.kde.kirigami as Kirigami

// Collapsed liquid-notch content: spinning circular album art on the left,
// short date/time in the centre, animated waveform on the right.
Item {
    id: root

    property bool playing: false
    property string artUrl: ""
    property color accentColor: Kirigami.Theme.highlightColor
    property color textColor: Kirigami.Theme.textColor
    property bool interactive: true

    signal hovered
    signal hoverExited
    signal clicked

    MouseArea {
        anchors.fill: parent
        enabled: root.interactive
        hoverEnabled: root.interactive
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
        onEntered: root.hovered()
        onExited: root.hoverExited()
    }

    // ---------- spinning circular album art ----------
    Item {
        id: artFrame
        anchors.left: parent.left
        anchors.leftMargin: 7
        anchors.verticalCenter: parent.verticalCenter
        width: Math.max(18, parent.height - 10)
        height: width

        property real angle: 0

        Image {
            id: artImage
            anchors.fill: parent
            source: root.artUrl
            fillMode: Image.PreserveAspectCrop
            asynchronous: false
            cache: false
            visible: false
            onStatusChanged: artCanvas.requestPaint()
        }

        Canvas {
            id: artCanvas
            anchors.fill: parent

            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                ctx.save();
                ctx.beginPath();
                ctx.arc(width / 2, height / 2, Math.min(width, height) / 2, 0, Math.PI * 2);
                ctx.clip();

                if (artImage.status === Image.Ready) {
                    ctx.translate(width / 2, height / 2);
                    ctx.rotate(artFrame.angle * Math.PI / 180);
                    ctx.drawImage(artImage, -width / 2, -height / 2, width, height);
                } else {
                    ctx.fillStyle = Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.35);
                    ctx.fill();
                }
                ctx.restore();
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, 0.10)
        }

        Kirigami.Icon {
            anchors.centerIn: parent
            width: parent.width * 0.55
            height: width
            source: "media-album-cover"
            color: root.accentColor
            visible: artImage.status !== Image.Ready
        }

        Timer {
            interval: 40
            running: root.visible && root.opacity > 0.01
            repeat: true
            onTriggered: {
                artFrame.angle = (artFrame.angle + (root.playing ? 1.6 : 0.55)) % 360;
                artCanvas.requestPaint();
            }
        }
    }

    // ---------- centred time & date ----------
    Row {
        id: clockRow
        anchors.centerIn: parent
        spacing: 6

        property string timeText: ""
        property string dateText: ""

        function updateTime() {
            const now = new Date();
            timeText = Qt.formatTime(now, "h:mm AP");
            dateText = Qt.formatDate(now, "ddd, MMM d");
        }

        Component.onCompleted: updateTime()

        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: root.textColor
            font.pixelSize: 11
            font.bold: true
            text: clockRow.timeText
        }

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 1
            height: 10
            radius: 0.5
            color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.28)
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.72)
            font.pixelSize: 11
            font.weight: Font.Medium
            text: clockRow.dateText
        }
    }

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: clockRow.updateTime()
    }

    // ---------- waveform ----------
    Waveform {
        anchors.right: parent.right
        anchors.rightMargin: 9
        anchors.verticalCenter: parent.verticalCenter
        active: root.playing
        barColor: root.playing ? "#ece6c8" : Qt.rgba(0.92, 0.90, 0.80, 0.45)
        barCount: 5
        barWidth: 2
        barSpacing: 2
        maxBarHeight: 13
        minBarHeight: 3
    }
}
