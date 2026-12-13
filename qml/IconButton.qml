import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Item {
    id: root

    property string source: ""
    property string text: ""
    property bool primary: false
    property bool danger: false
    property color accentColor: Kirigami.Theme.highlightColor
    property color textColor: Kirigami.Theme.textColor
    property int size: 30

    signal clicked

    width: size
    height: size

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.primary
               ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.24)
               : (mouseArea.containsMouse
                  ? (root.danger
                     ? Qt.rgba(0.95, 0.30, 0.30, 0.22)
                     : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.12))
                  : "transparent")
    }

    Kirigami.Icon {
        anchors.centerIn: parent
        width: Math.round(root.size * (root.primary ? 0.55 : 0.5))
        height: width
        source: root.source
        color: root.primary
               ? root.accentColor
               : (root.danger && mouseArea.containsMouse ? "#ff6b6b" : root.textColor)
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    QQC2.ToolTip {
        visible: mouseArea.containsMouse && root.text !== ""
        text: root.text
        delay: 500
    }
}
