import QtQuick

// Small text action button used in the system-tray panel (Connect, Disconnect…).
Item {
    id: root

    property string text: ""
    property color accentColor: "#ffffff"
    property color textColor: "#ffffff"
    property bool subtle: false

    signal clicked

    implicitWidth: label.implicitWidth + 14
    implicitHeight: 20

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: root.subtle
               ? (mouse.containsMouse ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.14)
                                      : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.07))
               : (mouse.containsMouse ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.30)
                                      : Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.16))
        border.width: 1
        border.color: root.subtle
                      ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.14)
                      : Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.45)
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: root.subtle
               ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.85)
               : root.accentColor
        font.pixelSize: 10
        font.bold: true
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
