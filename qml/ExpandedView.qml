pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

// Compact expanded liquid-island content: spinning circular cover art,
// marquee title, date, progress bar, transport controls, and volume.
Item {
    id: root

    required property var player
    required property var volume
    required property var session
    required property var config

    property color textColor: "#f5f5f7"
    property color accentColor: Kirigami.Theme.highlightColor
    property bool settingsOpen: false
    readonly property bool interacting: volumeSlider.pressed || gapSlider.pressed

    signal sessionActionTriggered

    onVisibleChanged: {
        if (!visible) {
            settingsOpen = false;
        }
    }

    property string dateLabel: Qt.formatDate(new Date(), "ddd, MMM d")

    Timer {
        interval: 30000
        running: root.visible
        repeat: true
        onTriggered: root.dateLabel = Qt.formatDate(new Date(), "ddd, MMM d")
    }

    RowLayout {
        id: mediaView
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 14
        anchors.topMargin: 10
        anchors.bottomMargin: 12
        spacing: 12
        opacity: root.settingsOpen ? 0.0 : 1.0
        visible: opacity > 0.01

        Behavior on opacity { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

        // ---------- spinning circular cover ----------
        Item {
            id: artFrame
            Layout.preferredWidth: 76
            Layout.preferredHeight: 76
            Layout.topMargin: 14
            Layout.alignment: Qt.AlignVCenter

            property real angle: 0

            Image {
                id: coverImage
                anchors.fill: parent
                source: root.player.artUrl
                fillMode: Image.PreserveAspectCrop
                asynchronous: false
                cache: false
                visible: false
                onStatusChanged: coverCanvas.requestPaint()
            }

            Canvas {
                id: coverCanvas
                anchors.fill: parent

                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.save();
                    ctx.beginPath();
                    ctx.arc(width / 2, height / 2, Math.min(width, height) / 2, 0, Math.PI * 2);
                    ctx.clip();

                    if (coverImage.status === Image.Ready) {
                        ctx.translate(width / 2, height / 2);
                        ctx.rotate(artFrame.angle * Math.PI / 180);
                        ctx.drawImage(coverImage, -width / 2, -height / 2, width, height);
                    } else {
                        ctx.fillStyle = Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.30);
                        ctx.fill();
                    }
                    ctx.restore();
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.12)
            }

            Kirigami.Icon {
                anchors.centerIn: parent
                width: 30
                height: 30
                source: "media-album-cover"
                color: root.accentColor
                visible: coverImage.status !== Image.Ready
            }

            Timer {
                interval: 40
                running: root.visible && root.opacity > 0.01
                repeat: true
                onTriggered: {
                    artFrame.angle = (artFrame.angle + (root.player.playing ? 1.6 : 0.55)) % 360;
                    coverCanvas.requestPaint();
                }
            }
        }

        // ---------- media info & controls ----------
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 2

            Item { Layout.fillHeight: true }

            // Title + top-right session actions (logout, restart, shutdown)
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Item {
                    id: titleClip
                    Layout.fillWidth: true
                    Layout.preferredHeight: titleText.implicitHeight
                    Layout.alignment: Qt.AlignVCenter
                    clip: true

                    Text {
                        id: titleText
                        x: 0
                        text: root.player.title !== "" ? root.player.title : qsTr("No media playing")
                        color: root.textColor
                        font.pixelSize: 13
                        font.bold: true

                        readonly property real overflow: Math.max(0, implicitWidth - titleClip.width)

                        onOverflowChanged: {
                            if (overflow <= 0.5) {
                                x = 0;
                            }
                        }

                        SequentialAnimation on x {
                            running: root.visible && titleText.overflow > 0.5
                            loops: Animation.Infinite
                            PauseAnimation { duration: 1200 }
                            NumberAnimation {
                                to: -titleText.overflow
                                duration: Math.max(2600, titleText.overflow * 38)
                                easing.type: Easing.InOutQuad
                            }
                            PauseAnimation { duration: 1200 }
                            NumberAnimation {
                                to: 0
                                duration: Math.max(2600, titleText.overflow * 38)
                                easing.type: Easing.InOutQuad
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
                    spacing: 2

                    IconButton {
                        size: 22
                        source: "system-log-out"
                        text: qsTr("Log Out")
                        accentColor: root.accentColor
                        textColor: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
                        onClicked: {
                            root.sessionActionTriggered();
                            root.session.logout();
                        }
                    }

                    IconButton {
                        size: 22
                        source: "system-reboot"
                        text: qsTr("Restart")
                        accentColor: root.accentColor
                        textColor: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
                        onClicked: {
                            root.sessionActionTriggered();
                            root.session.restart();
                        }
                    }

                    IconButton {
                        size: 22
                        danger: true
                        source: "system-shutdown"
                        text: qsTr("Shut Down")
                        accentColor: root.accentColor
                        textColor: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
                        onClicked: {
                            root.sessionActionTriggered();
                            root.session.shutdown();
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    Layout.fillWidth: true
                    text: root.player.artist !== "" ? root.player.artist
                          : (root.player.hasPlayer ? "" : qsTr("Play something to see it here"))
                    color: root.accentColor
                    font.pixelSize: 11
                    elide: Text.ElideRight
                    maximumLineCount: 1
                }

                Text {
                    text: root.dateLabel
                    color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.55)
                    font.pixelSize: 11
                    font.weight: Font.Medium
                }
            }

            Item { Layout.fillHeight: true }

            // Progress bar
            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 3

                Rectangle {
                    anchors.fill: parent
                    radius: 1.5
                    color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.18)
                }

                Rectangle {
                    width: parent.width * root.player.progress
                    height: parent.height
                    radius: 1.5
                    color: root.textColor
                    Behavior on width { NumberAnimation { duration: 250 } }
                }

                MouseArea {
                    anchors.fill: parent
                    anchors.topMargin: -4
                    anchors.bottomMargin: -4
                    enabled: root.player.hasPlayer && root.player.length > 0
                    cursorShape: Qt.PointingHandCursor
                    onClicked: mouse => {
                        const ratio = Math.max(0, Math.min(1, mouse.x / width));
                        root.player.seekRelative(Math.round(root.player.length * ratio) - root.player.position);
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 1
                Text {
                    text: root.player.formattedPosition
                    color: root.accentColor
                    font.pixelSize: 10
                    font.family: "monospace"
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: root.player.formattedLength
                    color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.55)
                    font.pixelSize: 10
                    font.family: "monospace"
                }
            }

            // Centred transport controls
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 2
                spacing: 10

                IconButton {
                    size: 28
                    source: "media-skip-backward"
                    text: qsTr("Previous")
                    accentColor: root.accentColor
                    textColor: root.textColor
                    onClicked: root.player.previous()
                }
                IconButton {
                    size: 32
                    primary: true
                    source: root.player.playing ? "media-playback-pause" : "media-playback-start"
                    text: qsTr("Play / Pause")
                    accentColor: root.accentColor
                    textColor: root.textColor
                    onClicked: root.player.playPause()
                }
                IconButton {
                    size: 28
                    source: "media-skip-forward"
                    text: qsTr("Next")
                    accentColor: root.accentColor
                    textColor: root.textColor
                    onClicked: root.player.next()
                }
            }

            // Volume row
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 1
                spacing: 8

                IconButton {
                    size: 22
                    source: root.volume.iconName
                    text: root.volume.muted ? qsTr("Unmute") : qsTr("Mute")
                    accentColor: root.accentColor
                    textColor: root.textColor
                    onClicked: root.volume.toggleMute()
                }

                Slider {
                    id: volumeSlider
                    Layout.preferredWidth: 132
                    from: 0
                    to: 100
                    stepSize: 1
                    value: root.volume.volume
                    accentColor: root.accentColor
                    textColor: root.textColor
                    onMoved: root.volume.setVolume(Math.round(value))
                }

                Text {
                    Layout.preferredWidth: 30
                    horizontalAlignment: Text.AlignRight
                    text: root.volume.volume + "%"
                    color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.72)
                    font.pixelSize: 10
                    font.family: "monospace"
                }
            }

            Item { Layout.fillHeight: true }
        }
    }

    // ---------- inline top-gap settings panel ----------
    ColumnLayout {
        id: settingsView
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        anchors.topMargin: 10
        anchors.bottomMargin: 12
        spacing: 8
        opacity: root.settingsOpen ? 1.0 : 0.0
        visible: opacity > 0.01

        Behavior on opacity { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            spacing: 8

            Text {
                text: qsTr("Window Top Gap")
                color: root.textColor
                font.pixelSize: 13
                font.bold: true
                Layout.fillWidth: true
            }

            Text {
                text: root.config.topGap + " px"
                color: root.accentColor
                font.pixelSize: 12
                font.bold: true
                font.family: "monospace"
            }
        }

        Text {
            Layout.fillWidth: true
            Layout.leftMargin: 24
            text: qsTr("Space reserved above maximized windows (0 px = no gap)")
            color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.58)
            font.pixelSize: 11
            elide: Text.ElideRight
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "0"
                color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.55)
                font.pixelSize: 10
                font.family: "monospace"
            }

            Slider {
                id: gapSlider
                Layout.fillWidth: true
                from: 0
                to: 48
                stepSize: 1
                value: root.config.topGap
                accentColor: root.accentColor
                textColor: root.textColor
                onMoved: root.config.topGap = Math.round(value)
            }

            Text {
                text: "48"
                color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.55)
                font.pixelSize: 10
                font.family: "monospace"
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 8

            Repeater {
                model: [
                    { label: qsTr("Flush (0)"), value: 0 },
                    { label: qsTr("Tight (20)"), value: 20 },
                    { label: qsTr("Subtle (26)"), value: 26 },
                    { label: qsTr("Island (34)"), value: 34 }
                ]

                delegate: Rectangle {
                    id: presetChip
                    required property var modelData
                    readonly property bool active: root.config.topGap === modelData.value

                    implicitWidth: presetText.implicitWidth + 14
                    implicitHeight: 22
                    radius: 11
                    color: active
                           ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.25)
                           : (presetMouse.containsMouse
                              ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.12)
                              : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.06))
                    border.width: 1
                    border.color: active
                                  ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.55)
                                  : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.10)

                    Text {
                        id: presetText
                        anchors.centerIn: parent
                        text: presetChip.modelData.label
                        color: presetChip.active ? root.accentColor : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.82)
                        font.pixelSize: 10
                        font.bold: presetChip.active
                    }

                    MouseArea {
                        id: presetMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.config.topGap = presetChip.modelData.value
                    }
                }
            }
        }

        Item { Layout.fillHeight: true }
    }

    // ---------- upper-left settings gear button ----------
    IconButton {
        id: gearButton
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 10
        anchors.topMargin: 8
        z: 2
        size: 22
        primary: root.settingsOpen
        source: "settings-configure"
        text: root.settingsOpen ? qsTr("Back to Media") : qsTr("Gap Settings")
        accentColor: root.accentColor
        textColor: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.78)
        onClicked: root.settingsOpen = !root.settingsOpen
    }

    // Keep the sliders in sync without fighting the user's drag
    Binding {
        target: volumeSlider
        property: "value"
        value: root.volume.volume
        when: !volumeSlider.pressed
        restoreMode: Binding.RestoreBindingOrValue
    }

    Binding {
        target: gapSlider
        property: "value"
        value: root.config.topGap
        when: !gapSlider.pressed
        restoreMode: Binding.RestoreBindingOrValue
    }
}
