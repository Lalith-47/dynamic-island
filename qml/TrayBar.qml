import QtQuick
import org.kde.kirigami as Kirigami

// Slim island-styled strip that sits directly under the expanded island and
// opens the full system-tray settings panel.
Item {
    id: root

    property int currentSection: -1
    property color textColor: "#f5f5f7"
    property color accentColor: Kirigami.Theme.highlightColor
    property color surfaceColor: "#050507"

    signal sectionClicked(int section)
    signal hoverChanged(bool hovered)

    implicitWidth: bar.width
    implicitHeight: 38

    // Geometry of a category button relative to this strip.
    function buttonGeometry(index) {
        const item = repeater.itemAt(index);
        if (!item) {
            return { x: 0, y: 0, width: 0, height: 0, cx: 0, top: 0, bottom: 0 };
        }
        const gx = bar.x + row.x + item.x;
        const gy = bar.y + row.y + item.y;
        return {
            x: gx,
            y: gy,
            width: item.width,
            height: item.height,
            cx: gx + item.width / 2,
            top: gy,
            bottom: gy + item.height
        };
    }

    HoverHandler {
        onHoveredChanged: root.hoverChanged(hovered)
    }

    Rectangle {
        id: bar
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        width: row.width + 10
        height: 30
        radius: 15
        color: Qt.rgba(root.surfaceColor.r, root.surfaceColor.g, root.surfaceColor.b, 0.92)
        border.width: 1
        border.color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.10)

        Row {
            id: row
            anchors.centerIn: parent
            spacing: 2

            Repeater {
                id: repeater
                model: [
                    { label: qsTr("Audio"), icon: "audio-volume-high-symbolic", idx: 0 },
                    { label: qsTr("Bluetooth"), icon: "network-bluetooth-activated-symbolic", idx: 1 },
                    { label: qsTr("Wi-Fi"), icon: "network-wireless-symbolic", idx: 2 },
                    { label: qsTr("Power"), icon: "battery-good-symbolic", idx: 3 },
                    { label: qsTr("Status"), icon: "notification-active-symbolic", idx: 4 }
                ]

                delegate: Rectangle {
                    id: chip
                    required property var modelData
                    readonly property bool active: root.currentSection === modelData.idx

                    width: chipRow.width + 14
                    height: 24
                    radius: 12
                    color: active
                           ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.22)
                           : (chipMouse.containsMouse
                              ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.10)
                              : "transparent")

                    Row {
                        id: chipRow
                        anchors.centerIn: parent
                        spacing: 5

                        Kirigami.Icon {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 13
                            height: 13
                            source: chip.modelData.icon
                            color: chip.active
                                   ? root.accentColor
                                   : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: chip.modelData.label
                            color: chip.active
                                   ? root.accentColor
                                   : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
                            font.pixelSize: 10
                            font.bold: chip.active
                        }
                    }

                    MouseArea {
                        id: chipMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.sectionClicked(chip.modelData.idx)
                    }
                }
            }
        }
    }
}
