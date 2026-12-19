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
    property bool mediaPlaying: false
    property string mediaTitle: ""
    property string mediaArtUrl: ""
    property color mediaAccent: "#4CC9F0"
    property var audioLevels: []
    property real wavePhase: 0.0
    property bool aiBusy: false
    property string aiServiceName: ""
    property string aiServiceAccent: "#4CC9F0"
    property string antigravityLogoUrl: ""

    implicitWidth: contentRow.implicitWidth + 36
    implicitHeight: 42
    width: implicitWidth
    height: implicitHeight
    bloomStrength: mediaPlaying ? 0.105 : 0.055
    depthStrength: 0.085
    accentColor: mediaPlaying ? mediaAccent : "#38BDF8"
    showDots: false

    Timer {
        interval: 66
        repeat: true
        running: pill.mediaPlaying && pill.visible
        onTriggered: pill.wavePhase += 0.38
    }

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: 10

        // Active video/media thumbnail (shown in collapsed pill when playing)
        Rectangle {
            visible: pill.mediaPlaying
            width: 24
            height: 24
            radius: 7
            color: Qt.rgba(pill.mediaAccent.r, pill.mediaAccent.g, pill.mediaAccent.b, 0.25)
            clip: true
            anchors.verticalCenter: parent.verticalCenter

            Image {
                anchors.fill: parent
                source: pill.mediaArtUrl
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: true
                visible: status === Image.Ready
            }

            // Play glyph fallback when no thumbnail
            Canvas {
                anchors.centerIn: parent
                width: 10
                height: 10
                visible: !pill.mediaArtUrl || pill.mediaArtUrl.length === 0
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = pill.mediaAccent.toString();
                    ctx.beginPath();
                    ctx.moveTo(2, 1);
                    ctx.lineTo(9, 5);
                    ctx.lineTo(2, 9);
                    ctx.closePath();
                    ctx.fill();
                }
            }
        }

        // Compact track title when playing (truncated cleanly)
        Text {
            visible: pill.mediaPlaying && pill.mediaTitle.length > 0
            text: pill.mediaTitle
            textFormat: Text.PlainText
            elide: Text.ElideRight
            maximumLineCount: 1
            width: Math.min(implicitWidth, 110)
            font.family: pill.fontFamily
            font.pixelSize: 13
            font.weight: Font.DemiBold
            color: pill.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.96) : Qt.rgba(1, 1, 1, 0.96)
            anchors.verticalCenter: parent.verticalCenter
        }

        // Idle clock (shown when no media is playing)
        Text {
            visible: !pill.mediaPlaying
            text: pill.timeText
            textFormat: Text.PlainText
            font.family: pill.fontFamily
            font.pixelSize: 14
            font.weight: Font.DemiBold
            color: pill.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.96) : Qt.rgba(1, 1, 1, 0.96)
            anchors.verticalCenter: parent.verticalCenter
        }

        Rectangle {
            visible: !pill.mediaPlaying
            width: 1
            height: 20
            radius: 0.5
            color: pill.hairlineColor
            anchors.verticalCenter: parent.verticalCenter
        }

        Row {
            visible: !pill.mediaPlaying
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

        // Live 5-bar audio spectrum in collapsed pill when media/video is playing
        Row {
            visible: pill.mediaPlaying
            height: 18
            spacing: 2.2
            anchors.verticalCenter: parent.verticalCenter

            Repeater {
                model: 5
                delegate: Rectangle {
                    required property int index
                    readonly property real lv: (pill.audioLevels && pill.audioLevels.length > index)
                        ? pill.audioLevels[index]
                        : 0
                    readonly property real fallback: 0.25 + 0.72 * Math.abs(Math.sin(pill.wavePhase + index * 0.95))
                    width: 2.6
                    height: Math.max(4, Math.min(18, 4 + 14 * (lv > 0.04 ? lv : fallback)))
                    radius: 1.3
                    color: pill.mediaAccent
                    anchors.verticalCenter: parent.verticalCenter
                }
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

        // Active AI service dot for non-bubble services (Antigravity, ChatGPT, and OpenCode
        // now render in their own detached status bubbles beside the pill).
        Rectangle {
            visible: pill.aiServiceName.length > 0
                && pill.aiServiceName !== "Antigravity"
                && pill.aiServiceName !== "ChatGPT"
                && pill.aiServiceName !== "OpenCode"
            width: 8
            height: 8
            radius: 4
            color: pill.aiServiceAccent
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
