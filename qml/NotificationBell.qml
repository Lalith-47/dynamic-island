import QtQuick
import org.kde.kirigami as Kirigami

// Circular bell alert docked next to the collapsed island (below, left, or right)
// whenever unread notifications exist.
Item {
    id: root

    property int unreadCount: 0
    property int pulseToken: 0
    property color textColor: "#f5f5f7"
    property color accentColor: Kirigami.Theme.highlightColor
    property color surfaceColor: "#050507"
    property color rimColor: Qt.rgba(1, 1, 1, 0.14)

    signal clicked
    signal hovered
    signal hoverExited

    implicitWidth: 30
    implicitHeight: 30
    width: 30
    height: 30

    property real ringScale: 1.0

    onPulseTokenChanged: {
        if (pulseToken > 0) {
            ringAnim.restart();
        }
    }

    SequentialAnimation {
        id: ringAnim
        ParallelAnimation {
            NumberAnimation {
                target: root
                property: "ringScale"
                to: 1.18
                duration: 130
                easing.type: Easing.OutCubic
            }
            SequentialAnimation {
                NumberAnimation { target: bellIcon; property: "rotation"; to: -15; duration: 70 }
                NumberAnimation { target: bellIcon; property: "rotation"; to: 15; duration: 90 }
                NumberAnimation { target: bellIcon; property: "rotation"; to: -9; duration: 80 }
                NumberAnimation { target: bellIcon; property: "rotation"; to: 0; duration: 70 }
            }
        }
        NumberAnimation {
            target: root
            property: "ringScale"
            to: 1.0
            duration: 220
            easing.type: Easing.OutBack
            easing.overshoot: 1.4
        }
    }

    Rectangle {
        id: circle
        anchors.centerIn: parent
        width: 30
        height: 30
        radius: 15
        scale: (mouseArea.containsMouse ? 1.08 : 1.0) * root.ringScale
        color: Qt.rgba(root.surfaceColor.r, root.surfaceColor.g, root.surfaceColor.b, 0.96)

        Behavior on scale { NumberAnimation { duration: 130; easing.type: Easing.OutCubic } }

        Kirigami.Icon {
            id: bellIcon
            anchors.centerIn: parent
            width: 15
            height: 15
            source: "notification-active-symbolic"
            color: root.accentColor
        }

        Rectangle {
            visible: root.unreadCount > 1
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.rightMargin: -2
            anchors.topMargin: -2
            width: countText.implicitWidth > 7 ? countText.implicitWidth + 5 : 13
            height: 13
            radius: 6.5
            color: root.accentColor
            border.width: 1
            border.color: root.surfaceColor

            Text {
                id: countText
                anchors.centerIn: parent
                text: root.unreadCount > 9 ? "9+" : String(root.unreadCount)
                color: "#050507"
                font.pixelSize: 8
                font.bold: true
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onEntered: root.hovered()
        onExited: root.hoverExited()
        onClicked: root.clicked()
    }
}
