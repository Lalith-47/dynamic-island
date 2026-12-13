import QtQuick

Item {
    id: root

    property bool active: true
    property color barColor: "white"
    property int barCount: 4
    property int barWidth: 3
    property int barSpacing: 3
    property int minBarHeight: 5
    property int maxBarHeight: 18

    implicitWidth: barCount * barWidth + (barCount - 1) * barSpacing
    implicitHeight: maxBarHeight

    Row {
        anchors.centerIn: parent
        spacing: root.barSpacing

        Repeater {
            model: root.barCount

            Rectangle {
                id: bar
                required property int index
                width: root.barWidth
                height: root.minBarHeight + (root.maxBarHeight - root.minBarHeight) * 0.55
                radius: width / 2
                color: root.barColor
                anchors.verticalCenter: parent.verticalCenter

                SequentialAnimation on height {
                    running: root.active
                    loops: Animation.Infinite
                    alwaysRunToEnd: true
                    PauseAnimation { duration: 120 + bar.index * 90 }
                    NumberAnimation {
                        to: root.minBarHeight + (root.maxBarHeight - root.minBarHeight) * (0.35 + (bar.index % 3) * 0.3)
                        duration: 380 + bar.index * 70
                        easing.type: Easing.InOutSine
                    }
                    NumberAnimation {
                        to: root.minBarHeight + (bar.index % 2 === 0 ? 6 : 1)
                        duration: 420 + bar.index * 50
                        easing.type: Easing.InOutSine
                    }
                }

                Behavior on height {
                    enabled: !root.active
                    NumberAnimation { duration: 220 }
                }
            }
        }
    }
}
