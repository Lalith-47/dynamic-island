pragma ComponentBehavior: Bound
import QtQuick

// Expanded voice-capture capsule shown when Wispr Flow is triggered via Ctrl+Space
// (or actively capturing microphone audio on Linux).
IslandSurface {
    id: card

    property string fontFamily: "Noto Sans"
    property string logoUrl: ""
    property bool capturing: false
    property var audioLevels: []
    property real wavePhase: 0.0

    signal dismissRequested()

    implicitWidth: 272
    implicitHeight: 54
    width: implicitWidth
    height: implicitHeight
    bloomStrength: 0.14
    depthStrength: 0.09
    accentColor: "#A855F7"
    showDots: false

    Timer {
        interval: 45
        repeat: true
        running: card.visible
        onTriggered: card.wavePhase += 0.28
    }

    Row {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 14
        spacing: 12

        // Wispr Flow icon on the left
        Item {
            width: 32
            height: 32
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                anchors.fill: parent
                radius: 10
                color: card.isLight ? Qt.rgba(0.55, 0.30, 0.90, 0.14) : Qt.rgba(0.66, 0.33, 0.97, 0.18)
                border.width: 1
                border.color: Qt.rgba(0.66, 0.33, 0.97, 0.42)
            }

            Image {
                id: wisprImg
                anchors.centerIn: parent
                width: 22
                height: 22
                source: card.logoUrl
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                cache: true
                smooth: true
                visible: card.logoUrl.length > 0 && status === Image.Ready
            }

            // Clean vector mic/wave fallback
            Row {
                anchors.centerIn: parent
                spacing: 2
                visible: !wisprImg.visible

                Repeater {
                    model: 3
                    delegate: Rectangle {
                        required property int index
                        width: 2.5
                        height: index === 1 ? 13 : 8
                        radius: 1.25
                        color: "#C084FC"
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            // Active live capture pulse dot
            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: "#34C759"
                border.width: 1.5
                border.color: card.baseColor
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: -2
                anchors.bottomMargin: -2
                opacity: 0.65 + 0.35 * Math.abs(Math.sin(card.wavePhase * 0.7))
            }
        }

        // Status labels
        Column {
            width: 102
            spacing: 1
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: "Wispr Flow"
                font.family: card.fontFamily
                font.pixelSize: 13
                font.weight: Font.Bold
                color: card.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.96) : "#FFFFFF"
            }

            Text {
                text: card.capturing ? "Listening…" : "Voice ready"
                font.family: card.fontFamily
                font.pixelSize: 11
                font.weight: Font.Medium
                color: card.isLight ? Qt.rgba(0.45, 0.25, 0.75, 0.92) : "#C084FC"
            }
        }

        // Animated voice waveform (9 bars)
        Row {
            height: 26
            spacing: 3
            anchors.verticalCenter: parent.verticalCenter

            Repeater {
                model: 9
                delegate: Rectangle {
                    required property int index
                    readonly property real envelope: Math.sin((index + 0.5) / 9.0 * Math.PI)
                    readonly property real lv: (card.audioLevels && card.audioLevels.length > 0)
                        ? Number(card.audioLevels[index % card.audioLevels.length] || 0)
                        : 0
                    readonly property real wave: 0.22 + 0.78 * Math.abs(Math.sin(card.wavePhase + index * 0.68))
                    readonly property real amp: Math.max(wave * envelope, lv * 1.15)

                    width: 3
                    height: Math.max(5, Math.min(26, 5 + 21 * amp))
                    radius: 1.5
                    color: index % 2 === 0 ? "#C084FC" : "#F472B6"
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton
        onTapped: card.dismissRequested()
    }
}
