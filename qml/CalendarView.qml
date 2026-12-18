pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

Item {
    id: root

    property int firstDayOverride: -1 // -1 = locale default, 0 = Sunday .. 6 = Saturday
    property date today: new Date()
    property int viewYear: today.getFullYear()
    property int viewMonth: today.getMonth() // 0..11

    readonly property var localeObj: Qt.locale()
    readonly property int firstDayOfWeek: {
        if (firstDayOverride >= 0 && firstDayOverride <= 6) {
            return firstDayOverride
        }
        // Qt.Locale Sunday = 7, Monday = 1 .. Saturday = 6 -> map Sunday to 0
        const d = localeObj.firstDayOfWeek
        return (d === Locale.Sunday || d === 7) ? 0 : d
    }

    readonly property var weekdayNames: {
        const names = []
        for (let i = 0; i < 7; ++i) {
            const jsDay = (firstDayOfWeek + i) % 7 // 0=Sun..6=Sat
            // Use a fixed reference Sunday (2023-01-01)
            const ref = new Date(2023, 0, 1 + jsDay)
            names.push(localeObj.toString(ref, "ddd").slice(0, 2))
        }
        return names
    }

    readonly property string monthYearLabel: {
        const d = new Date(viewYear, viewMonth, 1)
        return localeObj.toString(d, "MMMM yyyy")
    }

    readonly property var dayCells: {
        const cells = []
        const firstOfMonth = new Date(viewYear, viewMonth, 1)
        const leading = (firstOfMonth.getDay() - firstDayOfWeek + 7) % 7
        const daysInMonth = new Date(viewYear, viewMonth + 1, 0).getDate()
        const daysInPrev = new Date(viewYear, viewMonth, 0).getDate()

        for (let i = 0; i < 42; ++i) {
            let dayNum = 0
            let inMonth = false
            let cellYear = viewYear
            let cellMonth = viewMonth

            if (i < leading) {
                dayNum = daysInPrev - leading + 1 + i
                cellMonth = viewMonth - 1
                if (cellMonth < 0) {
                    cellMonth = 11
                    cellYear -= 1
                }
            } else if (i < leading + daysInMonth) {
                dayNum = i - leading + 1
                inMonth = true
            } else {
                dayNum = i - leading - daysInMonth + 1
                cellMonth = viewMonth + 1
                if (cellMonth > 11) {
                    cellMonth = 0
                    cellYear += 1
                }
            }

            const isToday = (cellYear === today.getFullYear()
                             && cellMonth === today.getMonth()
                             && dayNum === today.getDate())

            cells.push({
                day: dayNum,
                inMonth: inMonth,
                isToday: isToday
            })
        }
        return cells
    }

    function prevMonth(): void {
        if (viewMonth === 0) {
            viewMonth = 11
            viewYear -= 1
        } else {
            viewMonth -= 1
        }
    }

    function nextMonth(): void {
        if (viewMonth === 11) {
            viewMonth = 0
            viewYear += 1
        } else {
            viewMonth += 1
        }
    }

    function goToday(): void {
        const now = new Date()
        today = now
        viewYear = now.getFullYear()
        viewMonth = now.getMonth()
    }

    implicitWidth: Theme.s(392)
    implicitHeight: mainCol.implicitHeight + Theme.s(4)

    ColumnLayout {
        id: mainCol
        anchors.fill: parent
        spacing: Theme.s(6)

        // Header row: month/year + nav buttons
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.s(6)

            Rectangle {
                id: prevBtn
                Layout.preferredWidth: Theme.s(26)
                Layout.preferredHeight: Theme.s(26)
                radius: height / 2
                color: prevMouse.containsMouse ? Theme.surfaceTint : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "‹"
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("title")
                }

                MouseArea {
                    id: prevMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.prevMonth()
                }
            }

            Text {
                id: monthLabel
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                text: root.monthYearLabel
                textFormat: Text.PlainText
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize("title")
                font.weight: Font.DemiBold
                elide: Text.ElideRight

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.goToday()
                }
            }

            Rectangle {
                id: nextBtn
                Layout.preferredWidth: Theme.s(26)
                Layout.preferredHeight: Theme.s(26)
                radius: height / 2
                color: nextMouse.containsMouse ? Theme.surfaceTint : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "›"
                    color: Theme.textSecondary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("title")
                }

                MouseArea {
                    id: nextMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.nextMonth()
                }
            }
        }

        // Weekday header row
        GridLayout {
            Layout.fillWidth: true
            columns: 7
            rowSpacing: Theme.s(2)
            columnSpacing: Theme.s(2)

            Repeater {
                model: root.weekdayNames

                Text {
                    required property string modelData
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: modelData
                    textFormat: Text.PlainText
                    color: Theme.textMuted
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize("caption")
                    font.weight: Font.Medium
                }
            }
        }

        // 6 rows x 7 cols day grid — always fits all rows
        GridLayout {
            id: daysGrid
            Layout.fillWidth: true
            columns: 7
            rowSpacing: Theme.s(2)
            columnSpacing: Theme.s(2)

            Repeater {
                model: root.dayCells

                Item {
                    id: dayCell
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.max(Theme.s(22), dayText.implicitHeight + Theme.s(4))

                    Rectangle {
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height)
                        height: width
                        radius: width / 2
                        color: dayCell.modelData.isToday ? Theme.accentDefault : "transparent"
                    }

                    Text {
                        id: dayText
                        anchors.centerIn: parent
                        text: String(dayCell.modelData.day)
                        textFormat: Text.PlainText
                        color: {
                            if (dayCell.modelData.isToday) {
                                return Theme.isLight ? "#FFFFFF" : "#0B0B0E"
                            }
                            return dayCell.modelData.inMonth ? Theme.textPrimary : Theme.textMuted
                        }
                        opacity: dayCell.modelData.inMonth || dayCell.modelData.isToday ? 1.0 : 0.55
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSize("bodySmall")
                        font.weight: dayCell.modelData.isToday ? Font.Bold : Font.Normal
                    }
                }
            }
        }
    }
}
