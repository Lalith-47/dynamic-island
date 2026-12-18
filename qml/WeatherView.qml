pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var weather: null

    readonly property bool isEnabled: Boolean(weather && weather.enabled)
    readonly property bool isLoading: Boolean(weather && weather.loading)
    readonly property string errorText: (weather && weather.error) ? String(weather.error) : ""
    readonly property var hourlySlots: {
        if (!weather || !weather.hourly) {
            return []
        }
        return weather.hourly.slice(0, 6)
    }

    implicitWidth: Theme.s(392)
    implicitHeight: mainCol.implicitHeight + Theme.s(4)

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        spacing: Theme.s(10)

        // Privacy notice & opt-in gate when disabled
        Rectangle {
            visible: !root.isEnabled
            Layout.fillWidth: true
            implicitHeight: gateCol.implicitHeight + Theme.s(28)
            radius: Theme.s(14)
            color: Theme.surfaceTint

            ColumnLayout {
                id: gateCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: Theme.s(14)
                anchors.rightMargin: Theme.s(14)
                spacing: Theme.s(8)

                Text {
                    Layout.fillWidth: true
                    text: "Weather is disabled"
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("title")
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: "Privacy notice: Sends city or IP to wttr.in to fetch current conditions and hourly forecast."
                    textFormat: Text.PlainText
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("bodySmall")
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    Layout.alignment: Qt.AlignLeft
                    Layout.preferredWidth: enableLbl.implicitWidth + Theme.s(24)
                    Layout.preferredHeight: Math.max(Theme.s(28), enableLbl.implicitHeight + Theme.s(10))
                    radius: height / 2
                    color: Theme.accentDefault
                    opacity: enableMouse.containsMouse ? 0.9 : 1.0

                    Text {
                        id: enableLbl
                        anchors.centerIn: parent
                        text: "Enable Weather"
                        color: Theme.isLight ? "#FFFFFF" : "#0B0B0E"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: enableMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.weather) {
                                root.weather.enabled = true
                            }
                        }
                    }
                }
            }
        }

        // Enabled weather view
        ColumnLayout {
            visible: root.isEnabled
            Layout.fillWidth: true
            spacing: Theme.s(10)

            // Current summary row
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.s(12)

                Text {
                    text: (root.weather && root.weather.tempC !== "") ? (root.weather.tempC + "°") : "--°"
                    textFormat: Text.PlainText
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("display")
                    font.weight: Font.DemiBold
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.s(2)

                    Text {
                        Layout.fillWidth: true
                        text: (root.weather && root.weather.locationName !== "") ? String(root.weather.locationName) : "Weather"
                        textFormat: Text.PlainText
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("title")
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                    }

                    Text {
                        Layout.fillWidth: true
                        text: {
                            if (root.errorText !== "") {
                                return root.errorText
                            }
                            if (root.isLoading) {
                                return "Updating..."
                            }
                            return (root.weather && root.weather.condition) ? String(root.weather.condition) : "No data yet"
                        }
                        textFormat: Text.PlainText
                        color: root.errorText !== "" ? Theme.danger : Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        wrapMode: Text.WordWrap
                    }
                }

                Rectangle {
                    Layout.preferredWidth: Theme.s(26)
                    Layout.preferredHeight: Theme.s(26)
                    radius: height / 2
                    color: refreshMouse.containsMouse ? Theme.surfaceTint : "transparent"

                    Text {
                        anchors.centerIn: parent
                        text: "↻"
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("title")
                    }

                    MouseArea {
                        id: refreshMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.weather) {
                                root.weather.refresh()
                            }
                        }
                    }
                }
            }

            // Metrics strip (feels-like, wind, humidity)
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.s(8)

                Repeater {
                    model: [
                        { label: "Feels", value: (root.weather && root.weather.feelsLikeC !== "") ? (root.weather.feelsLikeC + "°C") : "--" },
                        { label: "Wind", value: (root.weather && root.weather.windKmph !== "") ? (root.weather.windKmph + " km/h") : "--" },
                        { label: "Humidity", value: (root.weather && root.weather.humidity !== "") ? (root.weather.humidity + "%") : "--" }
                    ]

                    Rectangle {
                        id: metricCard
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: metricCol.implicitHeight + Theme.s(12)
                        radius: Theme.s(10)
                        color: Theme.surfaceTint

                        ColumnLayout {
                            id: metricCol
                            anchors.centerIn: parent
                            spacing: Theme.s(1)

                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: String(metricCard.modelData.label)
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("caption")
                            }

                            Text {
                                Layout.alignment: Qt.AlignHCenter
                                text: String(metricCard.modelData.value)
                                textFormat: Text.PlainText
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                                font.weight: Font.Medium
                            }
                        }
                    }
                }
            }

            // 6 upcoming hourly slots
            RowLayout {
                visible: root.hourlySlots.length > 0
                Layout.fillWidth: true
                spacing: Theme.s(6)

                Repeater {
                    model: root.hourlySlots

                    Rectangle {
                        id: slotCard
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: slotCol.implicitHeight + Theme.s(10)
                        radius: Theme.s(10)
                        color: Theme.surfaceTint

                        ColumnLayout {
                            id: slotCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.leftMargin: Theme.s(4)
                            anchors.rightMargin: Theme.s(4)
                            spacing: Theme.s(2)

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: String(slotCard.modelData.time || "")
                                textFormat: Text.PlainText
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("caption")
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: (slotCard.modelData.tempC !== undefined && slotCard.modelData.tempC !== "")
                                      ? (String(slotCard.modelData.tempC) + "°")
                                      : "--"
                                textFormat: Text.PlainText
                                color: Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                                font.weight: Font.DemiBold
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: String(slotCard.modelData.condition || "")
                                textFormat: Text.PlainText
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("caption")
                                elide: Text.ElideRight
                            }
                        }
                    }
                }
            }
        }
    }
}
