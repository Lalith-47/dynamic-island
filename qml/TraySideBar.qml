import QtQuick
import org.kde.kirigami as Kirigami

// Vertical island-styled strip of system-tray category buttons, docked to the
// left or right of the expanded island and top-aligned with it.
Item {
    id: root

    property int currentSection: -1
    property int side: 1          // 1 = left of the island, 2 = right
    property color textColor: "#f5f5f7"
    property color accentColor: Kirigami.Theme.highlightColor
    property color surfaceColor: "#050507"

    signal sectionClicked(int section)
    signal hoverChanged(bool hovered)

    implicitWidth: 44
    implicitHeight: 148

    // Covers the 8 px bridge between the pill and the island too, so moving
    // the pointer onto the buttons does not collapse a hover-open island.
    HoverHandler {
        onHoveredChanged: root.hoverChanged(hovered)
    }

    Rectangle {
        id: pill
        x: root.side === 1 ? 0 : 8
        y: 0
        width: 36
        height: 148
        radius: 18
        color: Qt.rgba(root.surfaceColor.r, root.surfaceColor.g, root.surfaceColor.b, 0.92)
        border.width: 1
        border.color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.10)

        Column {
            id: buttons
            x: Math.round((pill.width - width) / 2)
            y: Math.round((pill.height - height) / 2)
            spacing: 4

            Repeater {
                id: repeater
                model: [
                    { icon: "audio-volume-high-symbolic", idx: 0 },
                    { icon: "network-bluetooth-activated-symbolic", idx: 1 },
                    { icon: "network-wireless-symbolic", idx: 2 },
                    { icon: "battery-good-symbolic", idx: 3 },
                    { icon: "notification-active-symbolic", idx: 4 }
                ]

                delegate: Rectangle {
                    id: chip
                    required property var modelData
                    readonly property bool active: root.currentSection === modelData.idx

                    width: 24
                    height: 24
                    radius: 12
                    color: active
                           ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.24)
                           : (chipMouse.containsMouse
                              ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.12)
                              : "transparent")

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 14
                        height: 14
                        source: chip.modelData.icon
                        color: chip.active
                               ? root.accentColor
                               : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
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

    // Geometry of a category button relative to this strip.
    function buttonGeometry(index) {
        const item = repeater.itemAt(index);
        if (!item) {
            return { x: 0, y: 0, width: 0, height: 0, cx: 0, top: 0, bottom: 0 };
        }
        const gx = pill.x + buttons.x + item.x;
        const gy = pill.y + buttons.y + item.y;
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
}
