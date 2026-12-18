pragma ComponentBehavior: Bound
import QtQuick

// 2x2 Performance dashboard matching the shared 380x184 expanded island footprint.
IslandSurface {
    id: bar

    property int fpsValue: 60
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

    width: 380
    height: 184
    accentColor: bar.baseAccent
    bloomStrength: 0.075
    depthStrength: 0.060
    showDots: true
    tabCount: 5
    activeTab: 4

    Row {
        x: 22
        y: 13
        width: bar.width - 54
        spacing: 8

        Text {
            text: "Performance"
            textFormat: Text.PlainText
            font.family: bar.fontFamily
            font.pixelSize: 14
            font.weight: Font.Bold
            color: bar.isLight ? "#14161A" : "#FFFFFF"
        }

        Text {
            text: "·  " + bar.fpsValue + " Hz"
            textFormat: Text.PlainText
            font.family: bar.fontFamily
            font.pixelSize: 12
            font.weight: Font.DemiBold
            color: bar.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.78)
            anchors.verticalCenter: parent.verticalCenter
        }
    }

    Grid {
        x: 22
        y: 40
        columns: 2
        columnSpacing: 10
        rowSpacing: 10

        Repeater {
            model: [
                { icon: "cpu", label: "CPU", value: Math.round(bar.cpuPct) + "%", pct: bar.cpuPct },
                { icon: "ram", label: "RAM", value: Math.round(bar.ramPct) + "%", pct: bar.ramPct },
                { icon: "gpu", label: "GPU", value: Math.round(bar.gpuPct) + "%", pct: bar.gpuPct },
                { icon: "disk", label: "DISK", value: Math.round(bar.diskPct) + "%", pct: bar.diskPct }
            ]
            delegate: Rectangle {
                id: cell
                required property var modelData
                readonly property color tint: bar.thresholdColor(modelData.pct)
                width: 162
                height: 58
                radius: 12
                color: bar.raisedFill

                Canvas {
                    x: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: 18
                    height: 18
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.reset();
                        const c = cell.tint.toString();
                        ctx.fillStyle = c;
                        ctx.strokeStyle = c;
                        ctx.lineWidth = 1.7;
                        ctx.lineCap = "round";
                        const k = cell.modelData.icon;
                        if (k === "cpu") {
                            ctx.strokeRect(4.5, 4.5, 9, 9);
                            ctx.fillRect(7, 7, 4, 4);
                        } else if (k === "ram") {
                            ctx.strokeRect(2.5, 5, 13, 8);
                            for (let x = 5; x <= 12; x += 2.6) ctx.fillRect(x, 7.2, 1.4, 3.6);
                        } else if (k === "gpu") {
                            ctx.strokeRect(2.5, 4.5, 13, 9);
                            ctx.beginPath(); ctx.arc(6.8, 9, 2.3, 0, Math.PI * 2); ctx.stroke();
                        } else {
                            for (let y = 5; y <= 13; y += 4) {
                                ctx.beginPath(); ctx.ellipse(3, y - 1.5, 12, 3.2); ctx.stroke();
                            }
                        }
                    }
                }

                Text {
                    x: 42
                    y: 9
                    text: cell.modelData.label
                    textFormat: Text.PlainText
                    font.family: bar.fontFamily
                    font.pixelSize: 11
                    color: bar.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.72)
                }

                Text {
                    x: 42
                    y: 23
                    text: cell.modelData.value
                    textFormat: Text.PlainText
                    font.family: bar.fontFamily
                    font.pixelSize: 17
                    font.weight: Font.Bold
                    color: bar.isLight ? "#14161A" : "#FFFFFF"
                }

                Rectangle {
                    x: 14
                    y: cell.height - 9
                    width: cell.width - 28
                    height: 3
                    radius: 1.5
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
