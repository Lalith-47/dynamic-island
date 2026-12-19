pragma ComponentBehavior: Bound
import QtQuick

// Expanded dashboard (380x184) for AI service resource usage (ChatGPT, Claude, etc.)
// and Antigravity process status / task-completed banner with the Antigravity logo.
IslandSurface {
    id: card

    property string fontFamily: "Noto Sans"
    property color baseAccent: "#4CC9F0"
    property bool bannerMode: false
    property string bannerTitle: "Completed"
    property string bannerSubtitle: "Antigravity"
    property string bannerKind: "antigravity"
    property string bannerLogoUrl: ""

    property bool antigravityRunning: false
    property bool antigravityBusy: false
    property double antigravityCpu: 0.0
    property int antigravityMemMb: 0
    property string antigravityStatus: "Active"
    property string antigravityLogoUrl: ""
    property var activeServices: []

    signal dismissRequested()

    implicitWidth: bannerMode ? 204 : 380
    implicitHeight: bannerMode ? 52 : 184
    width: implicitWidth
    height: implicitHeight
    bloomStrength: bannerMode ? 0.14 : (antigravityBusy ? 0.11 : 0.075)
    depthStrength: 0.09
    accentColor: bannerMode ? "#34C759" : baseAccent
    showDots: !bannerMode
    activeTab: 4
    tabCount: 5

    // Subtle rotating pulse when Antigravity is actively working
    property real pulsePhase: 0.0
    Timer {
        interval: 60
        repeat: true
        running: card.visible && card.antigravityBusy && !card.bannerMode
        onTriggered: card.pulsePhase += 0.16
    }

    // ---------- Task Completed Banner Mode (compact symbol + green "Completed") ----------
    Item {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 14
        visible: card.bannerMode

        Row {
            anchors.centerIn: parent
            spacing: 11

            Item {
                width: 30
                height: 30
                anchors.verticalCenter: parent.verticalCenter

                Rectangle {
                    anchors.fill: parent
                    radius: 9
                    color: Qt.rgba(0.20, 0.78, 0.35, 0.16)
                    border.width: 1
                    border.color: Qt.rgba(0.20, 0.78, 0.35, 0.45)
                }

                Image {
                    id: bannerIconImg
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    source: card.bannerLogoUrl.length > 0 ? card.bannerLogoUrl
                          : (card.bannerKind === "antigravity" ? card.antigravityLogoUrl : "")
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    smooth: true
                    visible: source.toString().length > 0 && status === Image.Ready
                }

                // OpenCode terminal glyph fallback inside completion popup
                Canvas {
                    anchors.centerIn: parent
                    width: 18
                    height: 18
                    visible: card.bannerKind === "opencode" && !bannerIconImg.visible
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.reset();
                        ctx.strokeStyle = card.isLight ? "#18181B" : "#F4F4F5";
                        ctx.lineWidth = 2.0;
                        ctx.lineCap = "round";
                        ctx.lineJoin = "round";
                        ctx.beginPath();
                        ctx.moveTo(3, 5);
                        ctx.lineTo(8.5, 9);
                        ctx.lineTo(3, 13);
                        ctx.stroke();
                        ctx.beginPath();
                        ctx.moveTo(10, 13);
                        ctx.lineTo(15, 13);
                        ctx.stroke();
                    }
                }

                // Generic initial fallback
                Text {
                    anchors.centerIn: parent
                    visible: card.bannerKind !== "opencode" && !bannerIconImg.visible
                    text: card.bannerSubtitle.length > 0 ? card.bannerSubtitle.charAt(0).toUpperCase() : "A"
                    font.family: card.fontFamily
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    color: "#34C759"
                }

                // Green completion checkmark badge
                Rectangle {
                    width: 13
                    height: 13
                    radius: 6.5
                    color: "#34C759"
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.rightMargin: -3
                    anchors.bottomMargin: -3
                    border.width: 1.5
                    border.color: card.baseColor

                    Text {
                        anchors.centerIn: parent
                        text: "✓"
                        font.pixelSize: 8
                        font.weight: Font.Bold
                        color: "#FFFFFF"
                    }
                }
            }

            Text {
                text: card.bannerTitle || "Completed"
                textFormat: Text.PlainText
                font.family: card.fontFamily
                font.pixelSize: 15
                font.weight: Font.Bold
                color: "#34C759"
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        TapHandler {
            onTapped: card.dismissRequested()
        }
    }

    // ---------- Normal AI Services & Antigravity Dashboard Mode ----------
    Column {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        anchors.topMargin: 10
        anchors.bottomMargin: 12
        spacing: 7
        visible: !card.bannerMode

        // Header: Antigravity process row
        Row {
            width: parent.width
            spacing: 10

            Rectangle {
                width: 34
                height: 34
                radius: 10
                color: card.isLight ? Qt.rgba(0, 0, 0, 0.06) : Qt.rgba(1, 1, 1, 0.08)
                anchors.verticalCenter: parent.verticalCenter

                Image {
                    anchors.centerIn: parent
                    width: 24
                    height: 24
                    source: card.antigravityLogoUrl
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    smooth: true
                    visible: status === Image.Ready
                }

                Text {
                    anchors.centerIn: parent
                    visible: card.antigravityLogoUrl.length === 0
                    text: "A"
                    font.family: card.fontFamily
                    font.pixelSize: 16
                    font.weight: Font.Bold
                    color: "#4CC9F0"
                }
            }

            Column {
                width: parent.width - 134
                anchors.verticalCenter: parent.verticalCenter
                spacing: 1

                Row {
                    spacing: 6
                    Text {
                        text: "Antigravity"
                        font.family: card.fontFamily
                        font.pixelSize: 14
                        font.weight: Font.DemiBold
                        color: card.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.96) : "#FFFFFF"
                    }
                    Rectangle {
                        width: 7
                        height: 7
                        radius: 3.5
                        anchors.verticalCenter: parent.verticalCenter
                        color: card.antigravityBusy ? "#FACC15"
                             : (card.antigravityRunning ? "#34C759" : "#6B7280")
                        opacity: card.antigravityBusy ? (0.45 + 0.55 * Math.abs(Math.sin(card.pulsePhase))) : 1.0
                    }
                }

                Text {
                    text: card.antigravityStatus
                    font.family: card.fontFamily
                    font.pixelSize: 11
                    color: card.antigravityBusy ? "#FACC15"
                         : (card.isLight ? Qt.rgba(0.3, 0.32, 0.35, 0.85) : Qt.rgba(1, 1, 1, 0.62))
                }
            }

            Column {
                width: 80
                anchors.verticalCenter: parent.verticalCenter
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignRight
                    text: card.antigravityRunning ? (card.antigravityCpu.toFixed(1) + "% CPU") : "--"
                    font.family: card.fontFamily
                    font.pixelSize: 12
                    font.weight: Font.DemiBold
                    color: card.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.92) : Qt.rgba(1, 1, 1, 0.92)
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignRight
                    text: card.antigravityRunning ? (card.antigravityMemMb + " MB") : "0 MB"
                    font.family: card.fontFamily
                    font.pixelSize: 10
                    color: card.isLight ? Qt.rgba(0.3, 0.32, 0.35, 0.78) : Qt.rgba(1, 1, 1, 0.55)
                }
            }
        }

        Rectangle {
            width: parent.width
            height: 1
            color: card.hairlineColor
        }

        Text {
            text: "AI Services Using Resources"
            font.family: card.fontFamily
            font.pixelSize: 11
            font.weight: Font.DemiBold
            color: card.isLight ? Qt.rgba(0.3, 0.32, 0.35, 0.85) : Qt.rgba(1, 1, 1, 0.58)
        }

        Column {
            width: parent.width
            spacing: 6

            Repeater {
                model: Math.min(3, card.activeServices ? card.activeServices.length : 0)
                delegate: Row {
                    required property int index
                    readonly property var svc: card.activeServices[index]
                    width: parent.width
                    spacing: 8

                    Rectangle {
                        width: 8
                        height: 8
                        radius: 4
                        color: svc.accent || "#4CC9F0"
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        width: parent.width - 146
                        text: svc.name || ""
                        elide: Text.ElideRight
                        font.family: card.fontFamily
                        font.pixelSize: 12
                        font.weight: Font.Medium
                        color: card.isLight ? Qt.rgba(0.08, 0.09, 0.1, 0.92) : Qt.rgba(1, 1, 1, 0.90)
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        width: 60
                        horizontalAlignment: Text.AlignRight
                        text: Number(svc.cpuPct || 0).toFixed(1) + "%"
                        font.family: card.fontFamily
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        color: svc.accent || "#4CC9F0"
                        anchors.verticalCenter: parent.verticalCenter
                    }

                    Text {
                        width: 62
                        horizontalAlignment: Text.AlignRight
                        text: (svc.memMb || 0) + " MB"
                        font.family: card.fontFamily
                        font.pixelSize: 11
                        color: card.isLight ? Qt.rgba(0.3, 0.32, 0.35, 0.82) : Qt.rgba(1, 1, 1, 0.62)
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            Text {
                visible: !card.activeServices || card.activeServices.length === 0
                text: "No active AI services detected"
                font.family: card.fontFamily
                font.pixelSize: 11
                color: card.isLight ? Qt.rgba(0.35, 0.37, 0.40, 0.7) : Qt.rgba(1, 1, 1, 0.45)
            }
        }
    }
}
