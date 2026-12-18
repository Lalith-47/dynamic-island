pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var lookup: null
    property string clipboardSuggestion: ""

    signal closeRequested()

    readonly property bool isEnabled: Boolean(lookup && lookup.enabled)
    readonly property bool isLoading: Boolean(lookup && lookup.loading)
    readonly property string resultTitle: (lookup && lookup.title) ? String(lookup.title) : ""
    readonly property string resultSummary: (lookup && lookup.summary) ? String(lookup.summary) : ""
    readonly property string resultSource: (lookup && lookup.source) ? String(lookup.source) : ""
    readonly property string errorText: (lookup && lookup.error) ? String(lookup.error) : ""
    readonly property var recentsList: (lookup && lookup.recents) ? lookup.recents : []

    function triggerSearch(q): void {
        const trimmed = String(q || "").trim()
        if (trimmed === "") {
            return
        }
        searchInput.text = trimmed
        if (lookup && lookup.enabled) {
            lookup.search(trimmed)
        }
    }

    function focusInput(): void {
        searchInput.forceActiveFocus()
    }

    implicitWidth: Theme.s(392)
    implicitHeight: mainCol.implicitHeight + Theme.s(4)

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        spacing: Theme.s(8)

        // Privacy gate when disabled
        Rectangle {
            visible: !root.isEnabled
            Layout.fillWidth: true
            implicitHeight: gateCol.implicitHeight + Theme.s(26)
            radius: Theme.s(14)
            color: Theme.surfaceTint

            ColumnLayout {
                id: gateCol
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: Theme.s(14)
                anchors.rightMargin: Theme.s(14)
                spacing: Theme.s(8)

                Text {
                    Layout.fillWidth: true
                    text: "Quick Lookup is disabled"
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("title")
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: "Privacy notice: Sends search queries only when you press Enter to Wiktionary, DictionaryAPI, or Wikipedia. Recents stay in memory only."
                    textFormat: Text.PlainText
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("bodySmall")
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    Layout.alignment: Qt.AlignLeft
                    Layout.preferredWidth: enableLookupLbl.implicitWidth + Theme.s(24)
                    Layout.preferredHeight: Math.max(Theme.s(28), enableLookupLbl.implicitHeight + Theme.s(10))
                    radius: height / 2
                    color: Theme.accentDefault
                    opacity: enableLookupMouse.containsMouse ? 0.9 : 1.0

                    Text {
                        id: enableLookupLbl
                        anchors.centerIn: parent
                        text: "Enable Lookup"
                        color: Theme.isLight ? "#FFFFFF" : "#0B0B0E"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: enableLookupMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.lookup) {
                                root.lookup.enabled = true
                            }
                        }
                    }
                }
            }
        }

        // Enabled search UI
        ColumnLayout {
            visible: root.isEnabled
            Layout.fillWidth: true
            spacing: Theme.s(8)

            // Search box
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Math.max(Theme.s(34), searchInput.implicitHeight + Theme.s(12))
                radius: Theme.s(12)
                color: Theme.surfaceTint

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Theme.s(12)
                    anchors.rightMargin: Theme.s(10)
                    spacing: Theme.s(6)

                    TextInput {
                        id: searchInput
                        Layout.fillWidth: true
                        color: Theme.textPrimary
                        selectionColor: Theme.accentDefault
                        selectedTextColor: Theme.isLight ? "#FFFFFF" : "#0B0B0E"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("body")
                        clip: true
                        verticalAlignment: TextInput.AlignVCenter
                        activeFocusOnTab: true

                        Keys.onReturnPressed: root.triggerSearch(text)
                        Keys.onEnterPressed: root.triggerSearch(text)
                        Keys.onEscapePressed: root.closeRequested()

                        Text {
                            anchors.fill: parent
                            verticalAlignment: Text.AlignVCenter
                            visible: searchInput.text === "" && !searchInput.activeFocus
                            text: "Look up a word or topic..."
                            color: Theme.textMuted
                            font: searchInput.font
                            elide: Text.ElideRight
                        }
                    }

                    Rectangle {
                        visible: searchInput.text !== ""
                        Layout.preferredWidth: Theme.s(20)
                        Layout.preferredHeight: Theme.s(20)
                        radius: height / 2
                        color: clearSearchMouse.containsMouse ? Theme.surfaceTint : "transparent"

                        Text {
                            anchors.centerIn: parent
                            text: "×"
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("body")
                        }

                        MouseArea {
                            id: clearSearchMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                searchInput.text = ""
                                if (root.lookup) {
                                    root.lookup.clear()
                                }
                            }
                        }
                    }
                }
            }

            // Clipboard suggestion chip
            Rectangle {
                visible: root.clipboardSuggestion.trim() !== ""
                Layout.fillWidth: true
                implicitHeight: clipChipRow.implicitHeight + Theme.s(10)
                radius: height / 2
                color: Theme.surfaceTint

                RowLayout {
                    id: clipChipRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: Theme.s(10)
                    anchors.rightMargin: Theme.s(10)
                    spacing: Theme.s(6)

                    Text {
                        text: "Clipboard:"
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("caption")
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.clipboardSuggestion.trim()
                        textFormat: Text.PlainText
                        color: Theme.accentDefault
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("caption")
                        elide: Text.ElideRight
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.triggerSearch(root.clipboardSuggestion)
                }
            }

            // Status / result card
            Rectangle {
                visible: root.isLoading || root.errorText !== "" || root.resultSummary !== ""
                Layout.fillWidth: true
                implicitHeight: resultCol.implicitHeight + Theme.s(18)
                radius: Theme.s(12)
                color: Theme.surfaceTint

                ColumnLayout {
                    id: resultCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: Theme.s(12)
                    anchors.rightMargin: Theme.s(12)
                    spacing: Theme.s(4)

                    Text {
                        visible: root.isLoading
                        Layout.fillWidth: true
                        text: "Searching..."
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                    }

                    Text {
                        visible: !root.isLoading && root.errorText !== ""
                        Layout.fillWidth: true
                        text: root.errorText
                        textFormat: Text.PlainText
                        color: Theme.danger
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        wrapMode: Text.WordWrap
                    }

                    Text {
                        visible: !root.isLoading && root.errorText === "" && root.resultTitle !== ""
                        Layout.fillWidth: true
                        text: root.resultTitle
                        textFormat: Text.PlainText
                        color: Theme.textPrimary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("title")
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Text {
                        visible: !root.isLoading && root.errorText === "" && root.resultSummary !== ""
                        Layout.fillWidth: true
                        text: root.resultSummary
                        textFormat: Text.PlainText
                        color: Theme.textSecondary
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        wrapMode: Text.WordWrap
                        maximumLineCount: 6
                        elide: Text.ElideRight
                    }

                    Text {
                        visible: !root.isLoading && root.errorText === "" && root.resultSource !== ""
                        Layout.fillWidth: true
                        text: "Source: " + root.resultSource
                        textFormat: Text.PlainText
                        color: Theme.textMuted
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("caption")
                        elide: Text.ElideRight
                    }
                }
            }

            // In-memory recents chips
            Flow {
                visible: root.recentsList.length > 0
                Layout.fillWidth: true
                spacing: Theme.s(6)

                Repeater {
                    model: root.recentsList

                    Rectangle {
                        id: recentChip
                        required property string modelData
                        width: recentLbl.implicitWidth + Theme.s(16)
                        height: Math.max(Theme.s(22), recentLbl.implicitHeight + Theme.s(6))
                        radius: height / 2
                        color: Theme.surfaceTint

                        Text {
                            id: recentLbl
                            anchors.centerIn: parent
                            text: recentChip.modelData
                            textFormat: Text.PlainText
                            color: Theme.textSecondary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.fontSize("caption")
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.triggerSearch(recentChip.modelData)
                        }
                    }
                }
            }
        }
    }
}
