pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: root

    property bool active: true
    property bool reactive: false
    property var levels: []
    property color barColor: "white"
    property int barCount: 5
    property int barWidth: 2
    property int barSpacing: 2
    property int minBarHeight: 3
    property int maxBarHeight: 14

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

                readonly property real levelValue: (root.reactive && root.levels.length > 0)
                    ? Number(root.levels[index % root.levels.length])
                    : 0.0

                width: root.barWidth
                height: {
                    if (!root.active) {
                        return root.minBarHeight + (root.maxBarHeight - root.minBarHeight) * 0.25;
                    }
                    if (root.reactive) {
                        return root.minBarHeight + (root.maxBarHeight - root.minBarHeight) * Math.max(0.14, Math.min(1.0, levelValue));
                    }
                    return root.minBarHeight + (root.maxBarHeight - root.minBarHeight) * 0.55;
                }
                radius: width / 2
                color: root.barColor
                anchors.verticalCenter: parent.verticalCenter

                SequentialAnimation on height {
                    running: root.active && !root.reactive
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
                    enabled: !root.active || root.reactive
                    NumberAnimation { duration: root.reactive ? 50 : 220; easing.type: Easing.OutQuad }
                }
            }
        }
    }
}
