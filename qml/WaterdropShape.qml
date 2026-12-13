import QtQuick
import QtQuick.Shapes

// Continuous top-attached liquid / waterdrop notch silhouette with concave
// outward-flaring top ears and smooth squircle bottom corners.
Item {
    id: root

    property color fillColor: "#050507"
    property color rimColor: Qt.rgba(1, 1, 1, 0.08)
    property real earRadius: 12
    property real bottomRadius: 15

    readonly property real er: Math.max(4, Math.min(earRadius, width * 0.16, height * 0.48))
    readonly property real br: Math.max(4, Math.min(bottomRadius, Math.max(4, (width - 2 * er) * 0.45), Math.max(4, height - er - 1)))

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        asynchronous: false

        // Subtle soft shadow underneath the liquid drop
        ShapePath {
            fillColor: Qt.rgba(0, 0, 0, 0.22)
            strokeColor: "transparent"

            startX: 0
            startY: 0
            PathCubic {
                x: root.er - 1.5
                y: root.er + 1.5
                control1X: (root.er - 1.5) * 0.62
                control1Y: 0
                control2X: root.er - 1.5
                control2Y: (root.er + 1.5) * 0.38
            }
            PathLine { x: root.er - 1.5; y: root.height + 2.5 - (root.br + 1.5) }
            PathCubic {
                x: root.er - 1.5 + (root.br + 1.5)
                y: root.height + 2.5
                control1X: root.er - 1.5
                control1Y: root.height + 2.5 - (root.br + 1.5) * 0.42
                control2X: root.er - 1.5 + (root.br + 1.5) * 0.42
                control2Y: root.height + 2.5
            }
            PathLine { x: root.width - root.er + 1.5 - (root.br + 1.5); y: root.height + 2.5 }
            PathCubic {
                x: root.width - root.er + 1.5
                y: root.height + 2.5 - (root.br + 1.5)
                control1X: root.width - root.er + 1.5 - (root.br + 1.5) * 0.42
                control1Y: root.height + 2.5
                control2X: root.width - root.er + 1.5
                control2Y: root.height + 2.5 - (root.br + 1.5) * 0.42
            }
            PathLine { x: root.width - root.er + 1.5; y: root.er + 1.5 }
            PathCubic {
                x: root.width
                y: 0
                control1X: root.width - root.er + 1.5
                control1Y: (root.er + 1.5) * 0.38
                control2X: root.width - (root.er - 1.5) * 0.62
                control2Y: 0
            }
            PathLine { x: 0; y: 0 }
        }

        // Main liquid notch body
        ShapePath {
            fillColor: root.fillColor
            strokeColor: "transparent"

            startX: 0
            startY: 0
            PathCubic {
                x: root.er
                y: root.er
                control1X: root.er * 0.62
                control1Y: 0
                control2X: root.er
                control2Y: root.er * 0.38
            }
            PathLine { x: root.er; y: root.height - root.br }
            PathCubic {
                x: root.er + root.br
                y: root.height
                control1X: root.er
                control1Y: root.height - root.br * 0.42
                control2X: root.er + root.br * 0.42
                control2Y: root.height
            }
            PathLine { x: root.width - root.er - root.br; y: root.height }
            PathCubic {
                x: root.width - root.er
                y: root.height - root.br
                control1X: root.width - root.er - root.br * 0.42
                control1Y: root.height
                control2X: root.width - root.er
                control2Y: root.height - root.br * 0.42
            }
            PathLine { x: root.width - root.er; y: root.er }
            PathCubic {
                x: root.width
                y: 0
                control1X: root.width - root.er
                control1Y: root.er * 0.38
                control2X: root.width - root.er * 0.62
                control2Y: 0
            }
            PathLine { x: 0; y: 0 }
        }

        // Subtle rim highlight along the lower & side contour (omits top y=0 edge)
        ShapePath {
            fillColor: "transparent"
            strokeColor: root.rimColor
            strokeWidth: 1
            capStyle: ShapePath.RoundCap

            startX: 0.5
            startY: 0.5
            PathCubic {
                x: root.er + 0.5
                y: root.er
                control1X: root.er * 0.62
                control1Y: 0.5
                control2X: root.er + 0.5
                control2Y: root.er * 0.38
            }
            PathLine { x: root.er + 0.5; y: root.height - root.br }
            PathCubic {
                x: root.er + root.br
                y: root.height - 0.5
                control1X: root.er + 0.5
                control1Y: root.height - root.br * 0.42
                control2X: root.er + root.br * 0.42
                control2Y: root.height - 0.5
            }
            PathLine { x: root.width - root.er - root.br; y: root.height - 0.5 }
            PathCubic {
                x: root.width - root.er - 0.5
                y: root.height - root.br
                control1X: root.width - root.er - root.br * 0.42
                control1Y: root.height - 0.5
                control2X: root.width - root.er - 0.5
                control2Y: root.height - root.br * 0.42
            }
            PathLine { x: root.width - root.er - 0.5; y: root.er }
            PathCubic {
                x: root.width - 0.5
                y: 0.5
                control1X: root.width - root.er - 0.5
                control1Y: root.er * 0.38
                control2X: root.width - root.er * 0.62
                control2Y: 0.5
            }
        }
    }
}
