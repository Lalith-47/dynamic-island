pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 Weather Dashboard (weather-v2.png, 380x184 logical).
IslandSurface {
    id: card

    property string cityName: "Ahmedabad"
    property string tempText: "31°"
    property string conditionText: "Partly cloudy"
    property string windText: "11 km/h ↗"
    property string feelsLikeText: "34°"
    property string humidityText: "42%"
    property string fontFamily: "Noto Sans"
    property color weatherAccent: "#38BDF8"

    signal enableRequested()

    width: 380
    height: 184
    accentColor: card.weatherAccent
    bloomStrength: 0.075
    depthStrength: 0.060
    showDots: true
    tabCount: 5
    activeTab: 2

    // Left hero column
    Item {
        x: 24
        y: 22
        width: 162
        height: 140

        Text {
            x: 0
            y: 4
            width: parent.width
            text: card.cityName
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font.family: card.fontFamily
            font.pixelSize: 13
            color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.85)
        }

        Row {
            x: -4
            y: 34
            spacing: 2

            // Layered cyan sun + cloud vector icon
            Canvas {
                width: 58
                height: 48
                anchors.verticalCenter: parent.verticalCenter
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    // Sun rays
                    ctx.strokeStyle = "#38BDF8";
                    ctx.lineWidth = 2.4;
                    ctx.lineCap = "round";
                    const sx = 17, sy = 17;
                    for (let i = 0; i < 8; ++i) {
                        const a = i * Math.PI / 4;
                        ctx.beginPath();
                        ctx.moveTo(sx + Math.cos(a) * 10.5, sy + Math.sin(a) * 10.5);
                        ctx.lineTo(sx + Math.cos(a) * 15, sy + Math.sin(a) * 15);
                        ctx.stroke();
                    }
                    // Sun disc
                    ctx.fillStyle = "#38BDF8";
                    ctx.beginPath();
                    ctx.arc(sx, sy, 7.6, 0, Math.PI * 2);
                    ctx.fill();
                    // Cloud
                    ctx.fillStyle = "#48C9F8";
                    ctx.beginPath();
                    ctx.arc(28, 32, 7.5, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.beginPath();
                    ctx.arc(38, 28, 10.5, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.beginPath();
                    ctx.arc(48, 32, 7.2, 0, Math.PI * 2);
                    ctx.fill();
                    ctx.fillRect(28, 31.5, 20, 8.0);
                }
            }

            Text {
                text: card.tempText
                textFormat: Text.PlainText
                font.family: card.fontFamily
                font.pixelSize: 44
                font.weight: Font.Bold
                color: card.isLight ? "#14161A" : "#FFFFFF"
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        Text {
            x: 0
            y: 98
            width: parent.width
            text: card.conditionText
            textFormat: Text.PlainText
            wrapMode: Text.WordWrap
            font.family: card.fontFamily
            font.pixelSize: 13
            font.weight: Font.DemiBold
            color: card.isLight ? "#14161A" : Qt.rgba(1, 1, 1, 0.94)
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: card.enableRequested()
        }
    }

    // Center vertical hairline divider
    Rectangle {
        x: 194
        y: 26
        width: 1
        height: 132
        color: card.hairlineColor
    }

    // Right 3 stacked metric pills
    Column {
        x: 210
        y: 22
        width: 144
        spacing: 10

        Repeater {
            model: [
                { icon: "wind", label: "Wind", value: card.windText },
                { icon: "temp", label: "Feels Like", value: card.feelsLikeText },
                { icon: "drop", label: "Humidity", value: card.humidityText }
            ]
            delegate: Rectangle {
                id: metricPill
                required property var modelData
                width: 144
                height: 40
                radius: 10
                color: card.raisedFill

                Canvas {
                    x: 11
                    anchors.verticalCenter: parent.verticalCenter
                    width: 16
                    height: 16
                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.reset();
                        const c = "#48B5D8";
                        ctx.fillStyle = c;
                        ctx.strokeStyle = c;
                        ctx.lineCap = "round";
                        ctx.lineWidth = 1.8;
                        const k = metricPill.modelData.icon;
                        if (k === "wind") {
                            ctx.beginPath(); ctx.moveTo(2, 5); ctx.lineTo(13, 5); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(2, 8.5); ctx.lineTo(14, 8.5); ctx.stroke();
                            ctx.beginPath(); ctx.moveTo(2, 12); ctx.lineTo(10, 12); ctx.stroke();
                        } else if (k === "temp") {
                            ctx.fillRect(6.5, 2.5, 3, 8.5);
                            ctx.beginPath(); ctx.arc(8, 2.5, 1.5, Math.PI, 0); ctx.fill();
                            ctx.beginPath(); ctx.arc(8, 12, 3.2, 0, Math.PI * 2); ctx.fill();
                        } else {
                            ctx.beginPath();
                            ctx.moveTo(8, 2);
                            ctx.quadraticCurveTo(13.5, 8.5, 13.5, 11);
                            ctx.arc(8, 11, 5.5, 0, Math.PI);
                            ctx.quadraticCurveTo(2.5, 8.5, 8, 2);
                            ctx.fill();
                        }
                    }
                }

                Column {
                    x: 34
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 1

                    Text {
                        text: metricPill.modelData.label
                        textFormat: Text.PlainText
                        font.family: card.fontFamily
                        font.pixelSize: 10
                        color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.72)
                    }
                    Text {
                        text: metricPill.modelData.value
                        textFormat: Text.PlainText
                        font.family: card.fontFamily
                        font.pixelSize: 13
                        font.weight: Font.Bold
                        color: card.isLight ? "#14161A" : "#FFFFFF"
                    }
                }
            }
        }
    }
}
