pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 capsule renderer (RENDER_SPEC.md §2).
// Flat material: downward depth shading + top radial accent bloom + subtle
// contour hairline + optional vertical 5-dot pagination along the right edge.
Item {
    id: surface

    property color baseColor: "#08080A"
    property real bgOpacity: 0.96
    property color accentColor: "#4CC9F0"
    property real bloomStrength: 0.075       // Media: 0.115, Idle: 0.055, others: 0.075
    property real depthStrength: 0.060       // Media/Idle: 0.085, others: 0.060
    property color borderColor: "#1E1E22"
    property real borderWidth: 0.8
    property bool isLight: false
    property bool glassTexture: false
    property string shapeStyle: "pill"       // "pill" | "notch" | "w11" | "plasma"
    property real customRadius: -1           // >= 0 overrides shapeStyle radius

    // Pagination dots (vertical, right edge)
    property bool showDots: false
    property int tabCount: 5
    property int activeTab: 0

    readonly property real resolvedRadius: {
        if (customRadius >= 0) {
            return Math.min(customRadius, Math.min(width, height) * 0.5);
        }
        if (shapeStyle === "notch") {
            return Math.min(16, Math.min(width, height) * 0.5);
        }
        if (shapeStyle === "w11") {
            return Math.min(8, Math.min(width, height) * 0.5);
        }
        if (shapeStyle === "plasma") {
            return Math.min(14, Math.min(width, height) * 0.5);
        }
        return Math.min(Math.min(height * 0.5, 48), Math.min(width, height) * 0.5);
    }

    // Material tokens shared by child cards
    readonly property color raisedFill: isLight
        ? Qt.rgba(0, 0, 0, 0.062)
        : Qt.rgba(1, 1, 1, 0.085)
    readonly property color raisedStrongFill: isLight
        ? Qt.rgba(0, 0, 0, 0.105)
        : Qt.rgba(1, 1, 1, 0.150)
    readonly property color hairlineColor: isLight
        ? Qt.rgba(0, 0, 0, 0.085)
        : Qt.rgba(1, 1, 1, 0.100)

    default property alias content: contentLayer.data

    // Main capsule base + depth + bloom via antialiased Canvas for crisp gradients & rounded clipping
    Canvas {
        id: bgCanvas
        anchors.fill: parent
        renderTarget: Canvas.FramebufferObject
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d");
            const w = width;
            const h = height;
            if (w <= 0 || h <= 0) return;

            ctx.reset();
            ctx.clearRect(0, 0, w, h);

            const r = surface.resolvedRadius;
            const topR = surface.shapeStyle === "notch" ? 0 : r;

            function roundedPath(inset) {
                const x = inset;
                const y = inset;
                const rw = Math.max(0, w - inset * 2);
                const rh = Math.max(0, h - inset * 2);
                const rt = Math.max(0, topR - inset);
                const rb = Math.max(0, r - inset);
                ctx.beginPath();
                ctx.moveTo(x + rt, y);
                ctx.lineTo(x + rw - rt, y);
                ctx.quadraticCurveTo(x + rw, y, x + rw, y + rt);
                ctx.lineTo(x + rw, y + rh - rb);
                ctx.quadraticCurveTo(x + rw, y + rh, x + rw - rb, y + rh);
                ctx.lineTo(x + rb, y + rh);
                ctx.quadraticCurveTo(x, y + rh, x, y + rh - rb);
                ctx.lineTo(x, y + rt);
                ctx.quadraticCurveTo(x, y, x + rt, y);
                ctx.closePath();
            }

            // Clip to capsule
            ctx.save();
            roundedPath(0);
            ctx.clip();

            // 1. Base solid fill
            ctx.fillStyle = Qt.rgba(surface.baseColor.r, surface.baseColor.g,
                                    surface.baseColor.b, surface.bgOpacity).toString();
            ctx.fillRect(0, 0, w, h);

            // 2. Top radial accent bloom
            if (surface.bloomStrength > 0.001) {
                ctx.save();
                ctx.translate(w * 0.5, 0);
                ctx.scale(w * 0.75, h * 1.15);
                const grad = ctx.createRadialGradient(0, 0, 0, 0, 0, 1);
                const a0 = surface.bloomStrength * surface.bgOpacity;
                grad.addColorStop(0.0, Qt.rgba(surface.accentColor.r, surface.accentColor.g,
                                               surface.accentColor.b, a0).toString());
                grad.addColorStop(0.65, Qt.rgba(surface.accentColor.r, surface.accentColor.g,
                                                surface.accentColor.b, a0 * 0.25).toString());
                grad.addColorStop(1.0, Qt.rgba(surface.accentColor.r, surface.accentColor.g,
                                               surface.accentColor.b, 0).toString());
                ctx.fillStyle = grad;
                ctx.fillRect(-1, -1, 2, 2);
                ctx.restore();
            }

            // 3. Soft downward depth shading
            if (surface.depthStrength > 0.001) {
                const dg = ctx.createLinearGradient(0, 0, 0, h);
                const ds = surface.depthStrength * (surface.isLight ? 0.55 : 1.0) * surface.bgOpacity;
                dg.addColorStop(0.0, "rgba(0,0,0,0)");
                dg.addColorStop(0.45, `rgba(0,0,0,${(ds * 0.25).toFixed(4)})`);
                dg.addColorStop(1.0, `rgba(0,0,0,${ds.toFixed(4)})`);
                ctx.fillStyle = dg;
                ctx.fillRect(0, 0, w, h);
            }

            // 3b. Optional glass top specular highlight (when glassTexture is enabled)
            if (surface.glassTexture) {
                const gg = ctx.createLinearGradient(0, 0, 0, Math.min(h * 0.45, 56));
                gg.addColorStop(0.0, surface.isLight ? "rgba(255,255,255,0.42)" : "rgba(255,255,255,0.16)");
                gg.addColorStop(0.35, surface.isLight ? "rgba(255,255,255,0.14)" : "rgba(255,255,255,0.05)");
                gg.addColorStop(1.0, "rgba(255,255,255,0)");
                ctx.fillStyle = gg;
                ctx.fillRect(0, 0, w, h);
            }

            ctx.restore();

            // 4. Subtle contour hairline
            if (surface.borderWidth > 0) {
                roundedPath(0.5);
                ctx.strokeStyle = surface.glassTexture
                    ? (surface.isLight ? "rgba(0,0,0,0.12)" : "rgba(255,255,255,0.20)")
                    : surface.borderColor.toString();
                ctx.lineWidth = surface.glassTexture ? 1.0 : surface.borderWidth;
                ctx.stroke();
            }
        }
    }

    onBaseColorChanged: bgCanvas.requestPaint()
    onBgOpacityChanged: bgCanvas.requestPaint()
    onAccentColorChanged: bgCanvas.requestPaint()
    onBloomStrengthChanged: bgCanvas.requestPaint()
    onDepthStrengthChanged: bgCanvas.requestPaint()
    onBorderColorChanged: bgCanvas.requestPaint()
    onShapeStyleChanged: bgCanvas.requestPaint()
    onCustomRadiusChanged: bgCanvas.requestPaint()
    onGlassTextureChanged: bgCanvas.requestPaint()
    onIsLightChanged: bgCanvas.requestPaint()

    Item {
        id: contentLayer
        anchors.fill: parent
    }

    // Vertical pagination dots (RENDER_SPEC.md §2: dotX = right - 10, spacing = 9, r = 2.5)
    Column {
        id: dotsCol
        visible: surface.showDots && surface.tabCount > 1
        anchors.right: parent.right
        anchors.rightMargin: 7.5
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        Repeater {
            model: surface.tabCount
            delegate: Rectangle {
                required property int index
                readonly property bool isCurrent: index === surface.activeTab
                width: 5
                height: 5
                radius: 2.5
                color: surface.isLight ? "#14161A" : "#FFFFFF"
                opacity: isCurrent ? 0.95 : 0.25
            }
        }
    }
}
