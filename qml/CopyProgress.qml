import QtQuick
import org.kde.kirigami as Kirigami

// Circular copy-progress badge shown next to the collapsed island while a
// KIO job (for example copying files to a USB drive) is running.
Item {
    id: root

    property int percent: 0
    property color accentColor: Kirigami.Theme.highlightColor
    property color surfaceColor: "#050507"

    implicitWidth: 30
    implicitHeight: 30
    width: 30
    height: 30

    signal clicked

    Rectangle {
        anchors.fill: parent
        radius: 15
        color: Qt.rgba(root.surfaceColor.r, root.surfaceColor.g, root.surfaceColor.b, 0.96)
    }

    Canvas {
        id: ring
        anchors.fill: parent

        onPaint: {
            const ctx = getContext("2d");
            ctx.reset();
            ctx.lineWidth = 3;
            ctx.lineCap = "round";
            ctx.strokeStyle = Qt.rgba(root.accentColor.r, root.accentColor.g,
                                      root.accentColor.b, 0.22);
            ctx.beginPath();
            ctx.arc(15, 15, 12, -Math.PI / 2, Math.PI * 1.5);
            ctx.stroke();

            if (root.percent > 0) {
                ctx.strokeStyle = root.accentColor;
                ctx.beginPath();
                ctx.arc(15, 15, 12, -Math.PI / 2,
                        -Math.PI / 2 + 2 * Math.PI * Math.min(root.percent, 100) / 100);
                ctx.stroke();
            }
        }

        Connections {
            target: root
            function onPercentChanged() { ring.requestPaint() }
            function onAccentColorChanged() { ring.requestPaint() }
        }
    }

    Kirigami.Icon {
        anchors.centerIn: parent
        width: 14
        height: 14
        source: "edit-copy-symbolic"
        color: root.accentColor
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
