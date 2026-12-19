pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 Media Player card (media-v2.png, 380x184 logical).
IslandSurface {
    id: card

    property string trackTitle: "Midnight City"
    property string artistName: "M83"
    property string elapsedText: "1:42"
    property string remainingText: "-2:19"
    property real progress: 0.44
    property bool playing: true
    property string artUrl: ""
    property color mediaAccent: "#E88B61"
    property string fontFamily: "Noto Sans"
    property var audioLevels: []
    property real wavePhase: 0.0
    property bool containsHover: cardHover.hovered
    activeTab: 0

    HoverHandler {
        id: cardHover
        blocking: false
    }

    Timer {
        interval: 66
        repeat: true
        running: card.playing && card.visible
        onTriggered: card.wavePhase += 0.42
    }

    signal playPauseClicked()
    signal previousClicked()
    signal nextClicked()
    signal seekRequested(real frac)

    width: 380
    height: 184
    accentColor: card.mediaAccent
    bloomStrength: 0.145
    depthStrength: 0.085
    showDots: true
    tabCount: 5

    // Album art 64x64 at (24, 20), radius 16
    Item {
        x: 24
        y: 20
        width: 64
        height: 64

        // Rounded warm gradient disc fallback (matches media-v2.png placeholder cover)
        Canvas {
            id: coverFallback
            anchors.fill: parent
            visible: artImg.status !== Image.Ready
            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                const r = 16;
                const w = width, h = height;
                ctx.beginPath();
                ctx.moveTo(r, 0); ctx.lineTo(w - r, 0); ctx.quadraticCurveTo(w, 0, w, r);
                ctx.lineTo(w, h - r); ctx.quadraticCurveTo(w, h, w - r, h);
                ctx.lineTo(r, h); ctx.quadraticCurveTo(0, h, 0, h - r);
                ctx.lineTo(0, r); ctx.quadraticCurveTo(0, 0, r, 0);
                ctx.closePath();
                ctx.clip();

                const g = ctx.createLinearGradient(0, 0, w, h);
                g.addColorStop(0.0, "#F5B86E");
                g.addColorStop(0.52, "#EE8768");
                g.addColorStop(1.0, "#CE6884");
                ctx.fillStyle = g;
                ctx.fillRect(0, 0, w, h);

                ctx.fillStyle = "rgba(95, 58, 42, 0.42)";
                ctx.beginPath(); ctx.arc(w * 0.5, h * 0.5, 19, 0, Math.PI * 2); ctx.fill();
                ctx.fillStyle = "rgba(65, 38, 28, 0.65)";
                ctx.beginPath(); ctx.arc(w * 0.5, h * 0.5, 6.5, 0, Math.PI * 2); ctx.fill();
            }
        }

        Image {
            id: artImg
            anchors.fill: parent
            source: card.artUrl
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: true
            visible: status === Image.Ready
        }

        // Bottom-right play badge
        Rectangle {
            width: 20
            height: 20
            radius: 10
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: -1
            anchors.bottomMargin: -1
            color: "#111216"

            Canvas {
                anchors.centerIn: parent
                width: 8
                height: 8
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = card.mediaAccent.toString();
                    ctx.beginPath();
                    ctx.moveTo(1.5, 0.5);
                    ctx.lineTo(7.2, 4.0);
                    ctx.lineTo(1.5, 7.5);
                    ctx.closePath();
                    ctx.fill();
                }
            }
        }
    }

    // Track title & artist
    Column {
        x: 106
        y: 34
        width: 196
        spacing: 5

        Text {
            width: parent.width
            text: card.trackTitle
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.family: card.fontFamily
            font.pixelSize: 15
            font.weight: Font.Bold
            color: card.isLight ? "#14161A" : "#FFFFFF"
        }

        Text {
            width: parent.width
            text: card.artistName
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.family: card.fontFamily
            font.pixelSize: 12
            font.weight: Font.Normal
            color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.88)
        }
    }

    // 7-bar live audio spectrum on right edge (flattens to dots when paused)
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 28
        y: 41
        height: 22
        spacing: 2.5

        Repeater {
            model: 7
            delegate: Rectangle {
                required property int index
                readonly property real lv: (card.audioLevels && card.audioLevels.length > (index % 5))
                    ? card.audioLevels[index % 5]
                    : 0
                readonly property real fallback: 0.20 + 0.78 * Math.abs(Math.sin(card.wavePhase + index * 0.85))
                width: 2.6
                height: card.playing
                    ? Math.max(4, Math.min(22, 4 + 18 * (lv > 0.04 ? lv : fallback)))
                    : 3
                radius: 1.3
                color: card.mediaAccent
                opacity: card.playing ? 1.0 : 0.45
                anchors.verticalCenter: parent.verticalCenter
                Behavior on height { NumberAnimation { duration: 75 } }
            }
        }
    }

    // Scrubber row (y = 114)
    Item {
        x: 24
        y: 105
        width: card.width - 48
        height: 18

        Text {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            text: card.elapsedText
            textFormat: Text.PlainText
            font.family: card.fontFamily
            font.pixelSize: 11
            color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.85)
        }

        Text {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: card.remainingText
            textFormat: Text.PlainText
            font.family: card.fontFamily
            font.pixelSize: 11
            color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.85)
        }

        Item {
            id: trackArea
            x: 42
            width: parent.width - 84
            height: parent.height

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                height: 4.5
                radius: 2.25
                color: card.raisedStrongFill

                Rectangle {
                    width: Math.max(0, Math.min(parent.width, parent.width * card.progress))
                    height: parent.height
                    radius: parent.radius
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: Qt.lighter(card.mediaAccent, 1.15) }
                        GradientStop { position: 1.0; color: card.mediaAccent }
                    }
                }
            }

            // Thumb with white core + accent ring
            Rectangle {
                x: Math.max(0, Math.min(parent.width - width, parent.width * card.progress - width * 0.5))
                anchors.verticalCenter: parent.verticalCenter
                width: 10
                height: 10
                radius: 5
                color: "#FFFFFF"
                border.color: card.mediaAccent
                border.width: 1.6
            }

            TapHandler {
                onTapped: (eventPoint) => card.seekRequested(Math.max(0, Math.min(1, eventPoint.position.x / trackArea.width)))
            }
            HoverHandler {
                cursorShape: Qt.PointingHandCursor
                blocking: false
            }
        }
    }

    // Transport buttons centered at y = 148, spacing = 64
    Item {
        width: 380
        y: 126
        height: 46

        // Prev (32x32)
        Rectangle {
            x: 190 - 64 - 16
            anchors.verticalCenter: parent.verticalCenter
            width: 32
            height: 32
            radius: 16
            color: card.isLight ? Qt.rgba(0, 0, 0, 0.06) : Qt.rgba(1, 1, 1, 0.055)

            Canvas {
                anchors.centerIn: parent
                width: 12
                height: 12
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = card.mediaAccent.toString();
                    ctx.fillRect(1.5, 1.5, 1.8, 9);
                    ctx.beginPath();
                    ctx.moveTo(10.5, 1.5);
                    ctx.lineTo(4.0, 6.0);
                    ctx.lineTo(10.5, 10.5);
                    ctx.closePath();
                    ctx.fill();
                }
            }
            TapHandler { onTapped: card.previousClicked() }
            HoverHandler { cursorShape: Qt.PointingHandCursor; blocking: false }
        }

        // Play/Pause (44x44) — animated morph, hover highlight, and press feedback
        Rectangle {
            id: playPauseBtn
            x: 190 - 22
            anchors.verticalCenter: parent.verticalCenter
            width: 44
            height: 44
            radius: 22
            color: playPauseHover.hovered
                ? (card.isLight ? Qt.rgba(0, 0, 0, 0.14) : Qt.rgba(1, 1, 1, 0.16))
                : (card.isLight ? Qt.rgba(0, 0, 0, 0.09) : Qt.rgba(1, 1, 1, 0.095))
            scale: playPauseTap.pressed ? 0.87 : (playPauseHover.hovered ? 1.05 : 1.0)

            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }
            Behavior on color { ColorAnimation { duration: 120 } }

            Canvas {
                id: playPauseCanvas
                anchors.centerIn: parent
                width: 14
                height: 14
                property real morphScale: 1.0
                scale: morphScale

                SequentialAnimation {
                    id: playPausePop
                    NumberAnimation { target: playPauseCanvas; property: "morphScale"; to: 0.72; duration: 70; easing.type: Easing.InQuad }
                    ScriptAction { script: playPauseCanvas.requestPaint() }
                    NumberAnimation { target: playPauseCanvas; property: "morphScale"; to: 1.0; duration: 180; easing.type: Easing.OutBack; easing.overshoot: 1.4 }
                }

                Connections {
                    target: card
                    function onPlayingChanged() { playPausePop.restart(); }
                    function onMediaAccentChanged() { playPauseCanvas.requestPaint(); }
                }

                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = card.mediaAccent.toString();
                    if (card.playing) {
                        ctx.fillRect(2.5, 1.5, 3.2, 11);
                        ctx.fillRect(8.3, 1.5, 3.2, 11);
                    } else {
                        ctx.beginPath();
                        ctx.moveTo(3.5, 1.2);
                        ctx.lineTo(12.2, 7.0);
                        ctx.lineTo(3.5, 12.8);
                        ctx.closePath();
                        ctx.fill();
                    }
                }
            }
            TapHandler {
                id: playPauseTap
                onTapped: card.playPauseClicked()
            }
            HoverHandler {
                id: playPauseHover
                cursorShape: Qt.PointingHandCursor
                blocking: false
            }
        }

        // Next (32x32)
        Rectangle {
            x: 190 + 64 - 16
            anchors.verticalCenter: parent.verticalCenter
            width: 32
            height: 32
            radius: 16
            color: card.isLight ? Qt.rgba(0, 0, 0, 0.06) : Qt.rgba(1, 1, 1, 0.055)

            Canvas {
                anchors.centerIn: parent
                width: 12
                height: 12
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.fillStyle = card.mediaAccent.toString();
                    ctx.fillRect(8.7, 1.5, 1.8, 9);
                    ctx.beginPath();
                    ctx.moveTo(1.5, 1.5);
                    ctx.lineTo(8.0, 6.0);
                    ctx.lineTo(1.5, 10.5);
                    ctx.closePath();
                    ctx.fill();
                }
            }
            TapHandler { onTapped: card.nextClicked() }
            HoverHandler { cursorShape: Qt.PointingHandCursor; blocking: false }
        }
    }
}
