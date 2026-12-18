pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var hardware: null
    property bool compactOverlay: false

    readonly property real cpuPct: (hardware && hardware.cpuPercent !== undefined) ? Math.max(0, Math.min(100, Number(hardware.cpuPercent))) : 0
    readonly property real ramPct: (hardware && hardware.ramPercent !== undefined) ? Math.max(0, Math.min(100, Number(hardware.ramPercent))) : 0
    readonly property real ramUsedGb: (hardware && hardware.ramUsedGb !== undefined) ? Number(hardware.ramUsedGb) : 0
    readonly property real ramTotalGb: (hardware && hardware.ramTotalGb !== undefined) ? Number(hardware.ramTotalGb) : 0
    readonly property bool gpuAvailable: Boolean(hardware && hardware.gpuAvailable)
    readonly property real gpuPct: (hardware && hardware.gpuPercent !== undefined) ? Math.max(0, Math.min(100, Number(hardware.gpuPercent))) : 0
    readonly property int gpuFreqMhz: (hardware && hardware.gpuFreqMhz !== undefined) ? Number(hardware.gpuFreqMhz) : 0
    readonly property real diskPct: (hardware && hardware.diskPercent !== undefined) ? Math.max(0, Math.min(100, Number(hardware.diskPercent))) : 0
    readonly property real diskFreeGb: (hardware && hardware.diskFreeGb !== undefined) ? Number(hardware.diskFreeGb) : 0
    readonly property real netRxKbps: (hardware && hardware.netRxKbps !== undefined) ? Math.max(0, Number(hardware.netRxKbps)) : 0
    readonly property real netTxKbps: (hardware && hardware.netTxKbps !== undefined) ? Math.max(0, Number(hardware.netTxKbps)) : 0

    function severityColor(pct): color {
        let sev = 0
        if (hardware && typeof hardware.severity === "function") {
            sev = Number(hardware.severity(pct))
        } else if (pct > 90) {
            sev = 2
        } else if (pct > 75) {
            sev = 1
        }
        if (sev >= 2) {
            return Theme.danger
        }
        if (sev === 1) {
            return Theme.warning
        }
        return Theme.accentDefault
    }

    function formatRate(kbps): string {
        if (kbps >= 1024) {
            return (kbps / 1024).toFixed(1) + " MB/s"
        }
        return Math.round(kbps) + " KB/s"
    }

    implicitWidth: compactOverlay ? compactRow.implicitWidth + Theme.s(20) : Theme.s(392)
    implicitHeight: compactOverlay ? Math.max(Theme.s(28), compactRow.implicitHeight + Theme.s(10)) : fullCol.implicitHeight + Theme.s(4)

    // Compact Game/Performance Overlay strip
    Rectangle {
        visible: root.compactOverlay
        anchors.fill: parent
        radius: height / 2
        color: Theme.bgTop

        RowLayout {
            id: compactRow
            anchors.centerIn: parent
            spacing: Theme.s(12)

            Text {
                text: "CPU " + Math.round(root.cpuPct) + "%"
                textFormat: Text.PlainText
                color: root.severityColor(root.cpuPct)
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("caption")
                font.weight: Font.DemiBold
            }

            Text {
                text: "RAM " + Math.round(root.ramPct) + "%"
                textFormat: Text.PlainText
                color: root.severityColor(root.ramPct)
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("caption")
                font.weight: Font.DemiBold
            }

            Text {
                visible: root.gpuAvailable
                text: "GPU " + Math.round(root.gpuPct) + "%"
                textFormat: Text.PlainText
                color: root.severityColor(root.gpuPct)
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("caption")
                font.weight: Font.DemiBold
            }

            Text {
                text: "↓" + root.formatRate(root.netRxKbps) + " ↑" + root.formatRate(root.netTxKbps)
                textFormat: Text.PlainText
                color: Theme.textSecondary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("caption")
            }
        }
    }

    // Full expanded dashboard view
    ColumnLayout {
        id: fullCol
        visible: !root.compactOverlay
        anchors.fill: parent
        spacing: Theme.s(8)

        Text {
            Layout.fillWidth: true
            text: "Hardware"
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize("title")
            font.weight: Font.DemiBold
        }

        // CPU / RAM / GPU / Disk bars
        Repeater {
            model: [
                {
                    label: "CPU",
                    pct: root.cpuPct,
                    detail: Math.round(root.cpuPct) + "%",
                    available: true
                },
                {
                    label: "RAM",
                    pct: root.ramPct,
                    detail: root.ramTotalGb > 0
                            ? (root.ramUsedGb.toFixed(1) + " / " + root.ramTotalGb.toFixed(1) + " GB")
                            : (Math.round(root.ramPct) + "%"),
                    available: true
                },
                {
                    label: "GPU",
                    pct: root.gpuPct,
                    detail: root.gpuAvailable
                            ? (Math.round(root.gpuPct) + "%" + (root.gpuFreqMhz > 0 ? (" • " + root.gpuFreqMhz + " MHz") : ""))
                            : "N/A (i915/xe)",
                    available: root.gpuAvailable
                },
                {
                    label: "Disk",
                    pct: root.diskPct,
                    detail: Math.round(root.diskPct) + "% (" + root.diskFreeGb.toFixed(0) + " GB free)",
                    available: true
                }
            ]

            ColumnLayout {
                id: metricRow
                required property var modelData
                Layout.fillWidth: true
                spacing: Theme.s(3)

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.s(6)

                    Text {
                        text: String(metricRow.modelData.label)
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        font.weight: Font.Medium
                    }

                    Item {
                        Layout.fillWidth: true
                    }

                    Text {
                        text: String(metricRow.modelData.detail)
                        textFormat: Text.PlainText
                        color: metricRow.modelData.available
                               ? (metricRow.modelData.pct > 75 ? root.severityColor(metricRow.modelData.pct) : Theme.textPrimary)
                               : Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("caption")
                    }
                }

                Rectangle {
                    id: barTrack
                    Layout.fillWidth: true
                    Layout.preferredHeight: Theme.s(5)
                    radius: height / 2
                    color: Theme.isLight ? Qt.rgba(0, 0, 0, 0.08) : Qt.rgba(1, 1, 1, 0.1)
                    clip: true

                    Rectangle {
                        visible: Boolean(metricRow.modelData.available)
                        height: parent.height
                        radius: height / 2
                        width: Math.round(parent.width * Math.max(0, Math.min(1, Number(metricRow.modelData.pct) / 100.0)))
                        color: root.severityColor(Number(metricRow.modelData.pct))

                        Behavior on width {
                            NumberAnimation {
                                duration: Theme.durationFor(220)
                                easing.type: Easing.OutCubic
                            }
                        }
                    }
                }
            }
        }

        // Network live throughput strip
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: netRow.implicitHeight + Theme.s(12)
            radius: Theme.s(10)
            color: Theme.surfaceTint

            RowLayout {
                id: netRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: Theme.s(10)
                anchors.rightMargin: Theme.s(10)
                spacing: Theme.s(8)

                Text {
                    text: "Network"
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("bodySmall")
                    font.weight: Font.Medium
                }

                Item {
                    Layout.fillWidth: true
                }

                Text {
                    text: "↓ " + root.formatRate(root.netRxKbps)
                    textFormat: Text.PlainText
                    color: Theme.success
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("caption")
                }

                Text {
                    text: "↑ " + root.formatRate(root.netTxKbps)
                    textFormat: Text.PlainText
                    color: Theme.accentDefault
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("caption")
                }
            }
        }
    }
}
