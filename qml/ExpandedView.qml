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
    readonly property bool interacting: volumeSlider.pressed || gapSlider.pressed || progressMouse.pressed

    signal sessionActionTriggered

    onVisibleChanged: {
        if (!visible) {
            settingsOpen = false;
        }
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

            Text {
                Layout.fillWidth: true
                text: root.player.artist !== "" ? root.player.artist
                      : (root.player.hasPlayer ? "" : qsTr("Play something to see it here"))
                color: root.accentColor
                font.pixelSize: 11
                elide: Text.ElideRight
                maximumLineCount: 1
                visible: text !== ""
            }

            Item { Layout.fillHeight: true }

            // Interactive YouTube-style progress scrubber
            Item {
                id: progressContainer
                Layout.fillWidth: true
                Layout.preferredHeight: 12

                readonly property bool seekEnabled: root.player.hasPlayer && root.player.length > 0 && root.player.canSeek
                readonly property bool active: progressMouse.containsMouse || progressMouse.pressed
                property real scrubRatio: 0.0
                property real hoverRatio: 0.0
                readonly property real displayedRatio: progressMouse.pressed ? scrubRatio : root.player.progress

                Item {
                    id: progressTrack
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: progressContainer.active && progressContainer.seekEnabled ? 5 : 3

                    Behavior on height { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }

                    Rectangle {
                        anchors.fill: parent
                        radius: height / 2
                        color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.18)
                    }

                    // Hover ghost preview fill
                    Rectangle {
                        height: parent.height
                        width: parent.width * progressContainer.hoverRatio
                        radius: height / 2
                        color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.28)
                        visible: progressMouse.containsMouse && !progressMouse.pressed && progressContainer.seekEnabled
                    }

                    // Active playback / scrub fill
                    Rectangle {
                        height: parent.height
                        width: parent.width * progressContainer.displayedRatio
                        radius: height / 2
                        color: progressContainer.active && progressContainer.seekEnabled ? root.accentColor : root.textColor
                        Behavior on width {
                            enabled: !progressMouse.pressed
                            NumberAnimation { duration: 220 }
                        }
                    }
                }

                // Scrubber thumb knob
                Rectangle {
                    id: progressThumb
                    width: 11
                    height: 11
                    radius: 5.5
                    anchors.verticalCenter: progressTrack.verticalCenter
                    x: Math.max(0, Math.min(progressContainer.width - width,
                                            progressContainer.width * progressContainer.displayedRatio - width / 2))
                    color: root.textColor
                    border.width: 1.5
                    border.color: root.accentColor
                    scale: progressMouse.pressed ? 1.22 : (progressContainer.active && progressContainer.seekEnabled ? 1.0 : 0.0)
                    visible: scale > 0.01

                    Behavior on scale { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                }

                // Floating preview timestamp above cursor/thumb
                Rectangle {
                    id: previewPill
                    readonly property real previewRatio: progressMouse.pressed ? progressContainer.scrubRatio : progressContainer.hoverRatio
                    visible: progressContainer.active && progressContainer.seekEnabled
                    width: previewLabel.implicitWidth + 10
                    height: 16
                    radius: 5
                    y: -15
                    x: Math.max(0, Math.min(progressContainer.width - width,
                                            progressContainer.width * previewRatio - width / 2))
                    color: Qt.rgba(0.06, 0.06, 0.08, 0.94)
                    border.width: 1
                    border.color: Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.16)
                    z: 3

                    Text {
                        id: previewLabel
                        anchors.centerIn: parent
                        text: root.player.formatDuration(Math.round(root.player.length * previewPill.previewRatio))
                        color: root.textColor
                        font.pixelSize: 9
                        font.bold: true
                        font.family: "monospace"
                    }
                }

                MouseArea {
                    id: progressMouse
                    anchors.fill: parent
                    anchors.topMargin: -4
                    anchors.bottomMargin: -4
                    enabled: progressContainer.seekEnabled
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor

                    function ratioAt(mx) {
                        return Math.max(0, Math.min(1, mx / width));
                    }

                    onPressed: mouse => {
                        progressContainer.scrubRatio = ratioAt(mouse.x);
                        progressContainer.hoverRatio = progressContainer.scrubRatio;
                    }
                    onPositionChanged: mouse => {
                        const r = ratioAt(mouse.x);
                        progressContainer.hoverRatio = r;
                        if (pressed) {
                            progressContainer.scrubRatio = r;
                        }
                    }
                    onReleased: mouse => {
                        const r = ratioAt(mouse.x);
                        progressContainer.scrubRatio = r;
                        root.player.seekTo(Math.round(root.player.length * r));
                    }
                    onWheel: wheel => {
                        const step = wheel.angleDelta.y > 0 ? 5000 : -5000;
                        root.player.seekTo(root.player.position + step);
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: -2
                Text {
                    text: progressMouse.pressed
                          ? root.player.formatDuration(Math.round(root.player.length * progressContainer.scrubRatio))
                          : root.player.formattedPosition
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
            text: root.config.hasTopPanel && root.config.alignTopPanel
                  ? qsTr("All top panels (34 px) share this gap above windows")
                  : qsTr("Space reserved above maximized windows (0 px = no gap)")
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
            spacing: 6

            Rectangle {
                id: alignChip
                visible: root.config.hasTopPanel
                readonly property bool active: root.config.alignTopPanel

                implicitWidth: alignText.implicitWidth + 14
                implicitHeight: 22
                radius: 11
                color: active
                       ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.25)
                       : (alignMouse.containsMouse
                          ? Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.12)
                          : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.06))
                border.width: 1
                border.color: active
                              ? Qt.rgba(root.accentColor.r, root.accentColor.g, root.accentColor.b, 0.55)
                              : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.10)

                Text {
                    id: alignText
                    anchors.centerIn: parent
                    text: qsTr("Align Panel")
                    color: alignChip.active ? root.accentColor : Qt.rgba(root.textColor.r, root.textColor.g, root.textColor.b, 0.82)
                    font.pixelSize: 10
                    font.bold: alignChip.active
                }

                MouseArea {
                    id: alignMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.config.alignTopPanel = !root.config.alignTopPanel
                }
            }

            Repeater {
                model: (root.config.hasTopPanel && root.config.alignTopPanel)
                       ? [
                           { label: qsTr("Touch (34)"), value: 34 },
                           { label: qsTr("Subtle (38)"), value: 38 },
                           { label: qsTr("Medium (42)"), value: 42 },
                           { label: qsTr("Airy (46)"), value: 46 }
                       ]
                       : [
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
