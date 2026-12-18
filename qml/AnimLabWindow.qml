pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.dynamicisland 1.0

// Interactive Animation Lab (`dynamic-island --anim-lab`).
// Shows a live spring-driven island preview + SwiftUI response/damping sliders
// + slow-motion factor + live oscilloscope curve with overshoot % and settle time.
Window {
    id: lab
    title: "Dynamic Island — Animation Lab"
    width: 780
    height: 620
    color: "#111318"
    visible: true

    SpringEngine { id: springEngine }

    property real expandResponse: 0.31
    property real expandDamping: 0.65
    property real collapseResponse: 0.38
    property real collapseDamping: 0.90
    property real slowMo: 1.0
    property bool previewExpanded: false

    // Live simulation data for the oscilloscope
    property var currentSim: springEngine.simulate(186, 380, expandResponse, expandDamping, 1.0)

    function runSim(expanded) {
        lab.previewExpanded = expanded;
        lab.currentSim = expanded
            ? springEngine.simulate(186, 380, lab.expandResponse, lab.expandDamping, 1.0)
            : springEngine.simulate(380, 186, lab.collapseResponse, lab.collapseDamping, 1.0);
        plotCanvas.requestPaint();
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 16

        // Title bar
        RowLayout {
            Layout.fillWidth: true
            Text {
                text: "Animation Lab — SwiftUI Spring Integrator"
                color: "#FFFFFF"
                font.pixelSize: 18
                font.weight: Font.Bold
                Layout.fillWidth: true
            }
            Text {
                text: "Overshoot: " + lab.currentSim.overshootPercent.toFixed(1) + "%   |   Settle: "
                      + lab.currentSim.settleTimeSec.toFixed(2) + " s"
                color: "#38BDF8"
                font.pixelSize: 13
                font.weight: Font.DemiBold
            }
        }

        // Live spring preview stage
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 220
            radius: 14
            color: "#1B1F28"

            IslandSurface {
                id: previewIsland
                anchors.centerIn: parent
                width: lab.previewExpanded ? 380 : 204
                height: lab.previewExpanded ? 184 : 42
                accentColor: "#38BDF8"
                bloomStrength: lab.previewExpanded ? 0.12 : 0.055
                showDots: lab.previewExpanded

                Behavior on width {
                    NumberAnimation {
                        duration: Math.round((lab.previewExpanded ? lab.expandResponse : lab.collapseResponse) * 1000 / Math.max(0.1, lab.slowMo))
                        easing.type: lab.previewExpanded ? Easing.OutBack : Easing.OutCubic
                    }
                }
                Behavior on height {
                    NumberAnimation {
                        duration: Math.round((lab.previewExpanded ? lab.expandResponse + 0.045 : lab.collapseResponse) * 1000 / Math.max(0.1, lab.slowMo))
                        easing.type: lab.previewExpanded ? Easing.OutBack : Easing.OutCubic
                    }
                }

                Text {
                    anchors.centerIn: parent
                    text: lab.previewExpanded ? "Expanded (380 × 184)" : "8:24 PM  |  31°"
                    color: "#FFFFFF"
                    font.pixelSize: lab.previewExpanded ? 15 : 13
                    font.weight: Font.DemiBold
                }
            }
        }

        // Controls row
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            QQC2.Button { text: "Expand"; onClicked: lab.runSim(true) }
            QQC2.Button { text: "Collapse"; onClicked: lab.runSim(false) }
            QQC2.Button { text: "Interrupt"; onClicked: lab.runSim(!lab.previewExpanded) }
            Item { Layout.fillWidth: true }
            Text { text: "Slow-mo: " + lab.slowMo.toFixed(1) + "×"; color: "#9B9BA5"; font.pixelSize: 12 }
            QQC2.Slider { from: 0.1; to: 1.0; stepSize: 0.1; value: lab.slowMo; onMoved: lab.slowMo = value; Layout.preferredWidth: 120 }
        }

        // Spring sliders
        GridLayout {
            Layout.fillWidth: true
            columns: 4
            rowSpacing: 8
            columnSpacing: 14

            Text { text: "Expand Response: " + lab.expandResponse.toFixed(2) + " s"; color: "#E9EEF6"; font.pixelSize: 12 }
            QQC2.Slider { from: 0.15; to: 0.80; value: lab.expandResponse; onMoved: { lab.expandResponse = value; lab.runSim(true); } Layout.fillWidth: true }
            Text { text: "Expand Damping: " + lab.expandDamping.toFixed(2); color: "#E9EEF6"; font.pixelSize: 12 }
            QQC2.Slider { from: 0.35; to: 1.20; value: lab.expandDamping; onMoved: { lab.expandDamping = value; lab.runSim(true); } Layout.fillWidth: true }

            Text { text: "Collapse Response: " + lab.collapseResponse.toFixed(2) + " s"; color: "#E9EEF6"; font.pixelSize: 12 }
            QQC2.Slider { from: 0.15; to: 0.80; value: lab.collapseResponse; onMoved: { lab.collapseResponse = value; lab.runSim(false); } Layout.fillWidth: true }
            Text { text: "Collapse Damping: " + lab.collapseDamping.toFixed(2); color: "#E9EEF6"; font.pixelSize: 12 }
            QQC2.Slider { from: 0.50; to: 1.30; value: lab.collapseDamping; onMoved: { lab.collapseDamping = value; lab.runSim(false); } Layout.fillWidth: true }
        }

        // Oscilloscope plot
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 12
            color: "#0C0E13"

            Canvas {
                id: plotCanvas
                anchors.fill: parent
                anchors.margins: 16
                onPaint: {
                    const ctx = getContext("2d");
                    const w = width, h = height;
                    ctx.reset();

                    // Target dashed line
                    const minV = 160, maxV = 420;
                    function mapY(v) { return h - ((v - minV) / (maxV - minV)) * h; }
                    const targetV = lab.previewExpanded ? 380 : 186;
                    ctx.strokeStyle = "rgba(255,255,255,0.18)";
                    ctx.setLineDash([4, 4]);
                    ctx.beginPath(); ctx.moveTo(0, mapY(targetV)); ctx.lineTo(w, mapY(targetV)); ctx.stroke();
                    ctx.setLineDash([]);

                    // Curve
                    const pts = lab.currentSim.samples;
                    if (!pts || pts.length < 2) return;
                    ctx.strokeStyle = lab.previewExpanded ? "#38BDF8" : "#34C759";
                    ctx.lineWidth = 2.4;
                    ctx.beginPath();
                    for (let i = 0; i < pts.length; ++i) {
                        const x = (pts[i].t / 1.0) * w;
                        const y = mapY(pts[i].v);
                        if (i === 0) ctx.moveTo(x, y);
                        else ctx.lineTo(x, y);
                    }
                    ctx.stroke();
                }
            }
        }
    }
}
