pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 Hardware Monitor Dashboard (hardware-monitor.png, 380x184 logical).
IslandSurface {
    id: card

    property real cpuPct: 34
    property string ramText: "12.4 / 15.9 GB"
    property real ramPct: 78
    property real gpuPct: 93
    property string netUpText: "1.2 Mbps"
    property string netDownText: "8.6 Mbps"
    property real diskPct: 61
    property string fontFamily: "Noto Sans"
    property color baseAccent: "#38BDF8"

    function thresholdColor(pct) {
        if (pct >= 90) return "#FF5952";
        if (pct >= 75) return "#FFB021";
        return card.baseAccent;
    }

    width: 380
    height: 184
    accentColor: card.baseAccent
    bloomStrength: 0.075
    depthStrength: 0.060
    showDots: true
    tabCount: 5
    activeTab: 3

    Text {
        x: 22
        y: 13
        text: "Hardware Monitor"
        textFormat: Text.PlainText
        font.family: card.fontFamily
        font.pixelSize: 14
        font.weight: Font.Bold
        color: card.isLight ? "#14161A" : "#FFFFFF"
    }

    Grid {
        x: 22
        y: 38
        columns: 2
        columnSpacing: 9
        rowSpacing: 6

        Repeater {
            model: [
                { icon: "cpu", label: "CPU", value: Math.round(card.cpuPct) + "%", pct: card.cpuPct, hasBar: true },
                { icon: "up", label: "NET UP", value: card.netUpText, pct: -1, hasBar: false },
                { icon: "ram", label: "RAM", value: card.ramText, pct: card.ramPct, hasBar: true },
                { icon: "down", label: "NET DOWN", value: card.netDownText, pct: -1, hasBar: false },
                { icon: "gpu", label: "GPU", value: Math.round(card.gpuPct) + "%", pct: card.gpuPct, hasBar: true },
                { icon: "disk", label: "DISK", value: Math.round(card.diskPct) + "%", pct: card.diskPct, hasBar: true }
            ]
            delegate: Rectangle {
                id: tile
                required property var modelData
                readonly property color tint: modelData.hasBar ? card.thresholdColor(modelData.pct) : card.baseAccent
                width: 162
                height: 38
                radius: 9
                color: card.raisedFill

                Canvas {
                    x: 9
                    anchors.verticalCenter: parent.verticalCenter
                    width: 16
                    height: 16
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.reset();
                        const c = tile.tint.toString();
                        ctx.fillStyle = c;
                        ctx.strokeStyle = c;
                        ctx.lineWidth = 1.6;
                        ctx.lineCap = "round";
                        ctx.lineJoin = "round";
                        const k = tile.modelData.icon;
                        if (k === "cpu") {
                            ctx.strokeRect(4, 4, 8, 8);
                            ctx.fillRect(6, 6, 4, 4);
                            for (let p = 5.5; p <= 10.5; p += 2.5) {
                                ctx.beginPath(); ctx.moveTo(p, 1.5); ctx.lineTo(p, 4); ctx.stroke();
                                ctx.beginPath(); ctx.moveTo(p, 12); ctx.lineTo(p, 14.5); ctx.stroke();
                                ctx.beginPath(); ctx.moveTo(1.5, p); ctx.lineTo(4, p); ctx.stroke();
                                ctx.beginPath(); ctx.moveTo(12, p); ctx.lineTo(14.5, p); ctx.stroke();
                            }
                        } else if (k === "ram") {
                            ctx.strokeRect(2, 4.5, 12, 7);
                            for (let x = 4; x <= 11; x += 2.5) ctx.fillRect(x, 6, 1.4, 4);
                        } else if (k === "gpu") {
                            ctx.strokeRect(2, 4, 12, 8);
                            ctx.beginPath(); ctx.arc(6, 8, 2.2, 0, Math.PI * 2); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(10, 6.5); ctx.lineTo(12, 6.5); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(10, 9.5); ctx.lineTo(12, 9.5); ctx.stroke();
                        } else if (k === "disk") {
                            for (let y = 4; y <= 12; y += 4) {
                                ctx.beginPath(); ctx.ellipse(2.5, y - 1.5, 11, 3.2); ctx.stroke();
                            }
                        } else if (k === "up") {
                            ctx.beginPath(); ctx.moveTo(8, 13); ctx.lineTo(8, 3); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(4, 7); ctx.lineTo(8, 3); ctx.lineTo(12, 7); ctx.stroke();
                        } else {
                            ctx.beginPath(); ctx.moveTo(8, 3); ctx.lineTo(8, 13); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(4, 9); ctx.lineTo(8, 13); ctx.lineTo(12, 9); ctx.stroke();
                        }
                    }
                }

                Text {
                    x: 31
                    y: 3
                    text: tile.modelData.label
                    textFormat: Text.PlainText
                    font.family: card.fontFamily
                    font.pixelSize: 10
                    color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.65)
                }

                Text {
                    x: 31
                    y: tile.modelData.hasBar ? 15 : 17
                    text: tile.modelData.value
                    textFormat: Text.PlainText
                    font.family: card.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    color: card.isLight ? "#14161A" : "#FFFFFF"
                }

                Rectangle {
                    visible: tile.modelData.hasBar
                    x: 31
                    y: tile.height - 6
                    width: tile.width - 40
                    height: 2.5
                    radius: 1.25
                    color: card.raisedStrongFill

                    Rectangle {
                        width: Math.max(0, Math.min(parent.width, parent.width * (tile.modelData.pct / 100.0)))
                        height: parent.height
                        radius: parent.radius
                        color: tile.tint
                    }
                }
            }
        }
    }
}
