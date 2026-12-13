import QtQuick

// Compact pill switch used by the system-tray page.
Item {
    id: root

    property bool checked: false
    property bool interactive: true
    property color accentColor: "white"
    property color textColor: "white"

    signal toggled

    implicitWidth: 34
    implicitHeight: 18

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.checked
               ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.85)
               : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.18)

        Behavior on color { ColorAnimation { duration: 130 } }
    }

    Rectangle {
        width: 14
        height: 14
        radius: 7
        y: 2
        x: root.checked ? root.width - width - 2 : 2
        color: "#ffffff"

        Behavior on x { NumberAnimation { duration: 130; easing.type: Easing.OutCubic } }
    }

    MouseArea {
        anchors.fill: parent
        enabled: root.interactive
        hoverEnabled: root.interactive
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled()
    }
}
