pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 Game Bar Strip (gamebar-v2.png, ~436x67 logical horizontal capsule).
IslandSurface {
    id: bar

    property int fpsValue: 144
    property real cpuPct: 34
    property real ramPct: 78
    property real gpuPct: 93
    property real diskPct: 61
    property string fontFamily: "Noto Sans"
    property color baseAccent: "#38BDF8"

    function thresholdColor(pct) {
        if (pct >= 90) return "#FF5952";
        if (pct >= 75) return "#FFB021";
        return bar.baseAccent;
    }

    width: 436
    height: 67
    accentColor: bar.baseAccent
    bloomStrength: 0.055
    depthStrength: 0.060
    showDots: false

    Row {
        anchors.centerIn: parent
        spacing: 8

        Repeater {
            model: [
                { icon: "fps", label: "FPS", value: String(bar.fpsValue), pct: -1, hasBar: false },
                { icon: "cpu", label: "CPU", value: Math.round(bar.cpuPct) + "%", pct: bar.cpuPct, hasBar: true },
                { icon: "ram", label: "RAM", value: Math.round(bar.ramPct) + "%", pct: bar.ramPct, hasBar: true },
                { icon: "gpu", label: "GPU", value: Math.round(bar.gpuPct) + "%", pct: bar.gpuPct, hasBar: true },
                { icon: "disk", label: "DISK", value: Math.round(bar.diskPct) + "%", pct: bar.diskPct, hasBar: true }
            ]
            delegate: Rectangle {
                id: cell
                required property var modelData
                readonly property color tint: modelData.hasBar ? bar.thresholdColor(modelData.pct) : bar.baseAccent
                width: 77
                height: 49
                radius: 11
                color: bar.raisedFill

                Canvas {
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    width: 15
                    height: 15
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.reset();
                        const c = cell.tint.toString();
                        ctx.fillStyle = c;
                        ctx.strokeStyle = c;
                        ctx.lineWidth = 1.5;
                        ctx.lineCap = "round";
                        const k = cell.modelData.icon;
                        if (k === "fps") {
                            ctx.beginPath(); ctx.arc(7.5, 7.5, 5.5, 0, Math.PI * 2); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(7.5, 7.5); ctx.lineTo(10.8, 4.5); ctx.stroke();
                        } else if (k === "cpu") {
                            ctx.strokeRect(4, 4, 7, 7);
                            ctx.fillRect(6, 6, 3, 3);
                        } else if (k === "ram") {
                            ctx.strokeRect(2, 4.5, 11, 6);
                            for (let x = 4; x <= 10; x += 2.2) ctx.fillRect(x, 6, 1.2, 3);
                        } else if (k === "gpu") {
                            ctx.strokeRect(2, 4, 11, 7);
                            ctx.beginPath(); ctx.arc(5.5, 7.5, 1.9, 0, Math.PI * 2); ctx.stroke();
                        } else {
                            for (let y = 4; y <= 11; y += 3.5) {
                                ctx.beginPath(); ctx.ellipse(2.5, y - 1.2, 10, 2.8); ctx.stroke();
                            }
                        }
                    }
                }

                Text {
                    x: 27
                    y: 6
                    text: cell.modelData.label
                    textFormat: Text.PlainText
                    font.family: bar.fontFamily
                    font.pixelSize: 10
                    color: bar.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.65)
                }

                Text {
                    x: 27
                    y: 19
                    text: cell.modelData.value
                    textFormat: Text.PlainText
                    font.family: bar.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    color: bar.isLight ? "#14161A" : "#FFFFFF"
                }

                Rectangle {
                    visible: cell.modelData.hasBar
                    x: 10
                    y: cell.height - 8
                    width: cell.width - 20
                    height: 2.5
                    radius: 1.25
                    color: bar.raisedStrongFill

                    Rectangle {
                        width: Math.max(0, Math.min(parent.width, parent.width * (cell.modelData.pct / 100.0)))
                        height: parent.height
                        radius: parent.radius
                        color: cell.tint
                    }
                }
            }
        }
    }
}
