pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var fileTray: null

    readonly property var trayItems: (fileTray && fileTray.items) ? fileTray.items : []
    readonly property int itemCount: trayItems.length

    function formatSize(bytes): string {
        const b = Number(bytes)
        if (!isFinite(b) || b < 0) {
            return ""
        }
        if (b >= 1024 * 1024 * 1024) {
            return (b / (1024 * 1024 * 1024)).toFixed(1) + " GB"
        }
        if (b >= 1024 * 1024) {
            return (b / (1024 * 1024)).toFixed(1) + " MB"
        }
        if (b >= 1024) {
            return Math.round(b / 1024) + " KB"
        }
        return b + " B"
    }

    implicitWidth: Theme.s(392)
    implicitHeight: Math.max(Theme.s(150), mainCol.implicitHeight + Theme.s(4))

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        spacing: Theme.s(8)

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.s(8)

            Text {
                Layout.fillWidth: true
                text: "File Tray"
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("title")
                font.weight: Font.DemiBold
            }

            Rectangle {
                visible: root.itemCount > 0
                Layout.preferredWidth: clearAllLbl.implicitWidth + Theme.s(14)
                Layout.preferredHeight: Math.max(Theme.s(22), clearAllLbl.implicitHeight + Theme.s(6))
                radius: height / 2
                color: clearAllMouse.containsMouse ? Theme.surfaceTint : "transparent"

                Text {
                    id: clearAllLbl
                    anchors.centerIn: parent
                    text: "Clear All"
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("caption")
                }

                MouseArea {
                    id: clearAllMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        if (root.fileTray) {
                            root.fileTray.clear()
                        }
                    }
                }
            }
        }

        // Drop zone shelf (reference-only — never copies files)
        Rectangle {
            id: shelf
            Layout.fillWidth: true
            Layout.preferredHeight: root.itemCount === 0 ? Theme.s(108) : Math.min(Theme.s(156), fileList.contentHeight + Theme.s(16))
            radius: Theme.s(14)
            color: dropArea.containsDrag
                   ? Qt.rgba(Theme.accentDefault.r, Theme.accentDefault.g, Theme.accentDefault.b, 0.16)
                   : Theme.surfaceTint

            Text {
                visible: root.itemCount === 0
                anchors.centerIn: parent
                width: parent.width - Theme.s(28)
                horizontalAlignment: Text.AlignHCenter
                text: dropArea.containsDrag
                      ? "Release to pin file references"
                      : "Drag files here (references only, never copied)"
                color: dropArea.containsDrag ? Theme.accentDefault : Theme.textMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("bodySmall")
                wrapMode: Text.WordWrap
            }

            ListView {
                id: fileList
                visible: root.itemCount > 0
                anchors.fill: parent
                anchors.margins: Theme.s(8)
                clip: true
                spacing: Theme.s(6)
                model: root.trayItems

                delegate: Rectangle {
                    id: rowItem
                    required property var modelData
                    required property int index

                    width: fileList.width
                    height: Math.max(Theme.s(36), fileInfoCol.implicitHeight + Theme.s(10))
                    radius: Theme.s(10)
                    color: rowMouse.containsMouse
                           ? (Theme.isLight ? Qt.rgba(0, 0, 0, 0.08) : Qt.rgba(1, 1, 1, 0.1))
                           : "transparent"

                    Drag.active: rowMouse.drag.active
                    Drag.dragType: Drag.Automatic
                    Drag.supportedActions: Qt.CopyAction | Qt.LinkAction
                    Drag.mimeData: ({
                        "text/uri-list": (root.fileTray && typeof root.fileTray.mimeUrlsAt === "function")
                                         ? String(root.fileTray.mimeUrlsAt(rowItem.index))
                                         : String(rowItem.modelData.url || "")
                    })

                    MouseArea {
                        id: rowMouse
                        anchors.fill: parent
                        anchors.rightMargin: Theme.s(28)
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        drag.target: rowItem
                        onClicked: {
                            if (root.fileTray) {
                                root.fileTray.openAt(rowItem.index)
                            }
                        }
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.s(8)
                        anchors.rightMargin: Theme.s(6)
                        spacing: Theme.s(8)

                        Text {
                            text: rowItem.modelData.isDir ? "📁" : "📄"
                            font.pixelSize: Theme.fontSize("body")
                        }

                        ColumnLayout {
                            id: fileInfoCol
                            Layout.fillWidth: true
                            spacing: Theme.s(1)

                            Text {
                                Layout.fillWidth: true
                                text: String(rowItem.modelData.name || rowItem.modelData.path || "")
                                textFormat: Text.PlainText
                                color: rowItem.modelData.exists === false ? Theme.danger : Theme.textPrimary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("bodySmall")
                                font.weight: Font.Medium
                                elide: Text.ElideMiddle
                            }

                            Text {
                                Layout.fillWidth: true
                                text: rowItem.modelData.exists === false
                                      ? "Missing file"
                                      : (rowItem.modelData.isDir ? "Folder" : root.formatSize(rowItem.modelData.sizeBytes))
                                textFormat: Text.PlainText
                                color: Theme.textMuted
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("caption")
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: Theme.s(22)
                            Layout.preferredHeight: Theme.s(22)
                            radius: height / 2
                            color: removeMouse.containsMouse ? Theme.surfaceTint : "transparent"

                            Text {
                                anchors.centerIn: parent
                                text: "×"
                                color: Theme.textSecondary
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.fontSize("body")
                            }

                            MouseArea {
                                id: removeMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    if (root.fileTray) {
                                        root.fileTray.removeAt(rowItem.index)
                                    }
                                }
                            }
                        }
                    }
                }
            }

            DropArea {
                id: dropArea
                anchors.fill: parent
                onDropped: function(drop) {
                    if (root.fileTray && drop.hasUrls) {
                        root.fileTray.addUrls(drop.urls)
                        drop.acceptProposedAction()
                    }
                }
            }
        }
    }
}
