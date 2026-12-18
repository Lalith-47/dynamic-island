pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 idle/privacy capsule (idle-v2.png, camera-detected-v2.png, mic-detected-v2.png).
// Logical size ~203x42 (auto-fits width cleanly).
IslandSurface {
    id: pill

    property string timeText: "8:24 PM"
    property string tempText: "31°"
    property string privacyMode: ""          // "" | "camera" | "mic"
    property string fontFamily: "Noto Sans"

    implicitWidth: contentRow.implicitWidth + 40
    implicitHeight: 42
    width: implicitWidth
    height: implicitHeight
    bloomStrength: 0.055
    depthStrength: 0.085
    accentColor: "#38BDF8"
    showDots: false

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: 12

        Text {
            text: pill.timeText
            textFormat: Text.PlainText
            font.family: pill.fontFamily
            font.pixelSize: 14
            font.weight: Font.DemiBold
            color: pill.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.96) : Qt.rgba(1, 1, 1, 0.96)
            anchors.verticalCenter: parent.verticalCenter
        }

        Rectangle {
            width: 1
            height: 20
            radius: 0.5
            color: pill.hairlineColor
            anchors.verticalCenter: parent.verticalCenter
        }

        Row {
            spacing: 7
            anchors.verticalCenter: parent.verticalCenter

            // Layered cyan cloud icon matching idle-v2.png
            Canvas {
                width: 18
                height: 16
                anchors.verticalCenter: parent.verticalCenter
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = "#38BDF8";
                    ctx.beginPath();
                    ctx.arc(5.5, 6.2, 3.2, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.fillStyle = "#48C9F8";
                    ctx.beginPath();
                    ctx.arc(10.2, 9.2, 4.1, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.beginPath();
                    ctx.arc(6.8, 10.6, 2.7, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.beginPath();
                    ctx.arc(13.6, 10.8, 2.6, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.fillRect(6.8, 10.4, 6.8, 3.0);
                }
            }

            Text {
                text: pill.tempText
                textFormat: Text.PlainText
                font.family: pill.fontFamily
                font.pixelSize: 14
                font.weight: Font.DemiBold
                color: pill.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.96) : Qt.rgba(1, 1, 1, 0.96)
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Rectangle {
            visible: pill.privacyMode === "camera" || pill.privacyMode === "mic"
            width: 9
            height: 9
            radius: 4.5
            color: pill.privacyMode === "camera" ? "#34C759" : "#FF9500"
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
