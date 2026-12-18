pragma ComponentBehavior: Bound
import QtQuick

// Exact Windhawk v1.5.0 Calendar Dashboard (calendar.png, 380x184 logical).
IslandSurface {
    id: card

    property int year: 2026
    property int month: 9                  // 1..12
    property int todayDay: 23
    property string monthName: "September"
    property string weekdayName: "Wednesday"
    property string fontFamily: "Noto Sans"
    property color calAccent: "#38BDF8"

    width: 380
    height: 184
    accentColor: card.calAccent
    bloomStrength: 0.075
    depthStrength: 0.060
    showDots: true
    tabCount: 5
    activeTab: 1

    readonly property int firstWeekday: new Date(year, month - 1, 1).getDay() // 0=Sun
    readonly property int daysInMonth: new Date(year, month, 0).getDate()
    readonly property int rowCount: Math.ceil((firstWeekday + daysInMonth) / 7)
    readonly property real colW: 28
    readonly property real gridStart: 134
    readonly property real datesTop: 41
    readonly property real rowH: (170 - datesTop) / Math.max(5, rowCount)

    // Hero card left: (22, 16, 93, 148), radius 12
    Rectangle {
        x: 22
        y: 16
        width: 93
        height: 148
        radius: 12
        color: card.raisedFill

        Text {
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            text: card.monthName
            textFormat: Text.PlainText
            font.family: card.fontFamily
            font.pixelSize: 12
            font.weight: Font.Bold
            color: card.calAccent
        }

        Text {
            anchors.top: parent.top
            anchors.topMargin: 27
            anchors.horizontalCenter: parent.horizontalCenter
            text: String(card.year)
            textFormat: Text.PlainText
            font.family: card.fontFamily
            font.pixelSize: 11
            color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.65)
        }

        Text {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: 4
            text: String(card.todayDay)
            textFormat: Text.PlainText
            font.family: card.fontFamily
            font.pixelSize: 52
            font.weight: Font.Bold
            color: card.isLight ? "#14161A" : "#FFFFFF"
        }

        Text {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            text: card.weekdayName
            textFormat: Text.PlainText
            font.family: card.fontFamily
            font.pixelSize: 12
            font.weight: Font.Bold
            color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.72)
        }
    }

    // Weekday initials
    Row {
        x: card.gridStart
        y: 16
        Repeater {
            model: ["S", "M", "T", "W", "T", "F", "S"]
            delegate: Text {
                required property string modelData
                width: card.colW
                height: 18
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: modelData
                textFormat: Text.PlainText
                font.family: card.fontFamily
                font.pixelSize: 12
                font.weight: Font.Bold
                color: card.isLight ? "#5B6270" : Qt.rgba(0.68, 0.68, 0.72, 0.58)
            }
        }
    }

    // Hairline rule under weekday headers
    Rectangle {
        x: card.gridStart + 2
        y: 37
        width: 7 * card.colW - 4
        height: 1
        color: card.hairlineColor
    }

    // Month dates grid
    Item {
        x: card.gridStart
        y: card.datesTop
        width: 7 * card.colW
        height: 170 - card.datesTop

        Repeater {
            model: card.daysInMonth
            delegate: Item {
                id: dayCell
                required property int index
                readonly property int dayNum: index + 1
                readonly property int slot: card.firstWeekday + index
                readonly property int col: slot % 7
                readonly property int row: Math.floor(slot / 7)
                readonly property bool isToday: dayNum === card.todayDay
                readonly property bool isWeekend: col === 0 || col === 6

                x: col * card.colW
                y: row * card.rowH
                width: card.colW
                height: card.rowH

                Rectangle {
                    visible: dayCell.isToday
                    anchors.centerIn: parent
                    width: Math.min(card.colW, card.rowH) - 3
                    height: width
                    radius: width * 0.5
                    color: card.calAccent
                }

                Text {
                    anchors.centerIn: parent
                    text: String(dayCell.dayNum)
                    textFormat: Text.PlainText
                    font.family: card.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.Bold
                    color: dayCell.isToday
                        ? "#FFFFFF"
                        : (dayCell.isWeekend
                            ? (card.isLight ? "#6F7785" : Qt.rgba(0.68, 0.68, 0.72, 0.58))
                            : (card.isLight ? "#14161A" : Qt.rgba(1, 1, 1, 0.90)))
                }
            }
        }
    }
}
