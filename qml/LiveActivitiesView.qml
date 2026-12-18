pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var controller: null

    readonly property var activityList: (controller && controller.activities) ? controller.activities : []
    readonly property bool hasActive: activityList.length > 0

    implicitWidth: Theme.s(392)
    implicitHeight: Math.max(Theme.s(72), contentCol.implicitHeight + Theme.s(4))

    ColumnLayout {
        id: contentCol
        anchors.fill: parent
        spacing: Theme.s(8)

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.s(8)

            Text {
                Layout.fillWidth: true
                text: "Live Activities"
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("title")
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            Rectangle {
                visible: root.hasActive
                Layout.preferredWidth: clearLabel.implicitWidth + Theme.s(14)
                Layout.preferredHeight: Math.max(Theme.s(22), clearLabel.implicitHeight + Theme.s(6))
                radius: height / 2
                color: clearMouse.containsMouse ? Theme.surfaceTint : "transparent"

                Text {
                    id: clearLabel
                    anchors.centerIn: parent
                    text: "Clear"
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("caption")
                }

                MouseArea {
                    id: clearMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.controller) {
                            root.controller.clear()
                        }
                    }
                }
            }
        }

        // Empty state
        Text {
            visible: !root.hasActive
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            Layout.topMargin: Theme.s(16)
            Layout.bottomMargin: Theme.s(16)
            text: "No active developer tasks.\nUse dynamic-island-cli push to display one."
            color: Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize("bodySmall")
            wrapMode: Text.WordWrap
        }

        // Activity cards (flat surfaceTint fills, no borders)
        Repeater {
            model: root.activityList

            Rectangle {
                id: card
                required property var modelData
                readonly property real rawProgress: (modelData.progress !== undefined) ? Number(modelData.progress) : -1
                readonly property bool indeterminate: rawProgress < 0
                readonly property real clampedProgress: Math.max(0.0, Math.min(1.0, rawProgress))

                Layout.fillWidth: true
                implicitHeight: cardCol.implicitHeight + Theme.s(16)
                radius: Theme.s(12)
                color: Theme.surfaceTint

                ColumnLayout {
                    id: cardCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: Theme.s(12)
                    anchors.rightMargin: Theme.s(12)
                    spacing: Theme.s(6)

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Theme.s(8)

                        Text {
                            Layout.fillWidth: true
                            text: String(card.modelData.title || card.modelData.id || "Task")
                            textFormat: Text.PlainText
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("body")
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }

                        Text {
                            visible: !card.indeterminate
                            text: Math.round(card.clampedProgress * 100) + "%"
                            textFormat: Text.PlainText
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("caption")
                        }

                        Rectangle {
                            Layout.preferredWidth: Theme.s(20)
                            Layout.preferredHeight: Theme.s(20)
                            radius: height / 2
                            color: dismissMouse.containsMouse ? Theme.surfaceTint : "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: "×"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("body")
                            }

                            MouseArea {
                                id: dismissMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (root.controller) {
                                        root.controller.dismiss(String(card.modelData.id || ""))
                                    }
                                }
                            }
                        }
                    }

                    // Progress track
                    Rectangle {
                        id: track
                        Layout.fillWidth: true
                        Layout.preferredHeight: Theme.s(4)
                        radius: height / 2
                        color: Theme.isLight ? Qt.rgba(0, 0, 0, 0.1) : Qt.rgba(1, 1, 1, 0.12)
                        clip: true

                        // Determinate bar
                        Rectangle {
                            visible: !card.indeterminate
                            height: parent.height
                            radius: height / 2
                            color: card.clampedProgress >= 1.0 ? Theme.success : Theme.accentDefault
                            width: Math.round(parent.width * card.clampedProgress)

                            Behavior on width {
                                NumberAnimation {
                                    duration: Theme.durationFor(180)
                                    easing.type: Easing.OutCubic
                                }
                            }
                        }

                        // Indeterminate sliding pill
                        Rectangle {
                            id: indetBar
                            visible: card.indeterminate
                            height: parent.height
                            width: Math.round(parent.width * 0.35)
                            radius: height / 2
                            color: Theme.accentDefault

                            SequentialAnimation on x {
                                running: card.indeterminate && root.visible && Theme.animationSpeed > 0
                                loops: Animation.Infinite
                                NumberAnimation {
                                    from: -indetBar.width
                                    to: track.width
                                    duration: Theme.durationFor(1100)
                                    easing.type: Easing.InOutQuad
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
