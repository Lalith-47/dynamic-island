pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property var lyrics: null
    property bool tickerMode: false

    readonly property bool isEnabled: Boolean(lyrics && lyrics.enabled)
    readonly property var lyricLines: (lyrics && lyrics.lines) ? lyrics.lines : []
    readonly property int activeIndex: (lyrics && lyrics.currentIndex !== undefined) ? lyrics.currentIndex : -1
    readonly property string tickerText: (lyrics && lyrics.currentLine) ? String(lyrics.currentLine) : ""
    readonly property bool isLoading: Boolean(lyrics && lyrics.loading)
    readonly property string errorText: (lyrics && lyrics.error) ? String(lyrics.error) : ""

    onActiveIndexChanged: {
        if (!tickerMode && activeIndex >= 0 && activeIndex < lyricList.count) {
            lyricList.positionViewAtIndex(activeIndex, ListView.Center)
        }
    }

    implicitWidth: Theme.s(392)
    implicitHeight: tickerMode ? Math.max(Theme.s(22), tickerLbl.implicitHeight + Theme.s(4)) : Theme.s(182)

    // Compact inline ticker helper for collapsed pill
    Text {
        id: tickerLbl
        visible: root.tickerMode
        anchors.fill: parent
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignHCenter
        text: root.isEnabled ? root.tickerText : ""
        textFormat: Text.PlainText
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize("bodySmall")
        elide: Text.ElideRight
    }

    // Full expanded lyrics view
    Item {
        visible: !root.tickerMode
        anchors.fill: parent

        // Privacy opt-in gate when disabled
        Rectangle {
            visible: !root.isEnabled
            anchors.fill: parent
            radius: Theme.s(14)
            color: Theme.surfaceTint

            ColumnLayout {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: Theme.s(14)
                anchors.rightMargin: Theme.s(14)
                spacing: Theme.s(8)

                Text {
                    Layout.fillWidth: true
                    text: "Synced Lyrics are disabled"
                    color: Theme.textPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("title")
                    font.weight: Font.DemiBold
                }

                Text {
                    Layout.fillWidth: true
                    text: "Privacy notice: Sends track metadata (title, artist, album, duration) to lrclib.net to fetch synced lyrics."
                    textFormat: Text.PlainText
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("bodySmall")
                    wrapMode: Text.WordWrap
                }

                Rectangle {
                    Layout.alignment: Qt.AlignLeft
                    Layout.preferredWidth: enableLyricsLbl.implicitWidth + Theme.s(24)
                    Layout.preferredHeight: Math.max(Theme.s(28), enableLyricsLbl.implicitHeight + Theme.s(10))
                    radius: height / 2
                    color: Theme.accentDefault
                    opacity: enableLyricsMouse.containsMouse ? 0.9 : 1.0

                    Text {
                        id: enableLyricsLbl
                        anchors.centerIn: parent
                        text: "Enable Lyrics"
                        color: Theme.isLight ? "#FFFFFF" : "#0B0B0E"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        font.weight: Font.DemiBold
                    }

                    MouseArea {
                        id: enableLyricsMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (root.lyrics) {
                                root.lyrics.enabled = true
                            }
                        }
                    }
                }
            }
        }

        // Enabled empty/loading/error state
        Text {
            visible: root.isEnabled && root.lyricLines.length === 0
            anchors.centerIn: parent
            width: parent.width - Theme.s(28)
            horizontalAlignment: Text.AlignHCenter
            text: {
                if (root.isLoading) {
                    return "Searching synced lyrics..."
                }
                if (root.errorText !== "") {
                    return root.errorText
                }
                return "No synced lyrics for this track"
            }
            textFormat: Text.PlainText
            color: root.errorText !== "" ? Theme.danger : Theme.textMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize("body")
            wrapMode: Text.WordWrap
        }

        // Smoothly scrolling centered lyrics list
        ListView {
            id: lyricList
            visible: root.isEnabled && root.lyricLines.length > 0
            anchors.fill: parent
            clip: true
            model: root.lyricLines
            spacing: Theme.s(8)
            highlightRangeMode: ListView.StrictlyEnforceRange
            preferredHighlightBegin: Math.max(0, (height - Theme.s(28)) / 2)
            preferredHighlightEnd: Math.max(Theme.s(28), (height + Theme.s(28)) / 2)
            currentIndex: Math.max(0, root.activeIndex)
            highlightMoveDuration: Theme.durationFor(260)

            delegate: Text {
                id: lineItem
                required property var modelData
                required property int index

                readonly property bool isCurrent: index === root.activeIndex
                readonly property int distance: root.activeIndex >= 0 ? Math.abs(index - root.activeIndex) : 0

                width: lyricList.width
                horizontalAlignment: Text.AlignHCenter
                text: String(modelData.text || "")
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                color: isCurrent ? Theme.textPrimary : Theme.textMuted
                opacity: isCurrent ? 1.0 : Math.max(0.28, 0.72 - distance * 0.16)
                font.family: Theme.fontFamily
                font.pixelSize: isCurrent ? Theme.fontSize("title") : Theme.fontSize("body")
                font.weight: isCurrent ? Font.DemiBold : Font.Normal

                Behavior on opacity {
                    NumberAnimation {
                        duration: Theme.durationFor(200)
                        easing.type: Easing.OutCubic
                    }
                }
            }
        }
    }
}
