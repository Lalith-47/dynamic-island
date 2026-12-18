#include "calendarcontroller.h"

#include <KHolidays/HolidayRegion>

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>

namespace {
QString unescapeIcsText(QString s)
{
    s.replace(QStringLiteral("\\n"), QStringLiteral(" "));
    s.replace(QStringLiteral("\\,"), QStringLiteral(","));
    s.replace(QStringLiteral("\\;"), QStringLiteral(";"));
    s.replace(QStringLiteral("\\\\"), QStringLiteral("\\"));
    return s.trimmed();
}

bool parseIcsDateTime(const QString &params, const QString &rawValue,
                      QDateTime &outDt, bool &outAllDay)
{
    const QString v = rawValue.trimmed();
    outAllDay = params.contains(QStringLiteral("VALUE=DATE"), Qt::CaseInsensitive)
                || (v.size() == 8 && !v.contains(QLatin1Char('T')));
    if (outAllDay && v.size() >= 8) {
        const QDate d = QDate::fromString(v.left(8), QStringLiteral("yyyyMMdd"));
        if (!d.isValid()) {
            return false;
        }
        outDt = QDateTime(d, QTime(0, 0));
        return true;
    }

    const bool isUtc = v.endsWith(QLatin1Char('Z'));
    const QString clean = isUtc ? v.chopped(1) : v;
    if (clean.size() >= 15) {
        QDateTime dt = QDateTime::fromString(clean.left(15), QStringLiteral("yyyyMMdd'T'HHmmss"));
        if (dt.isValid()) {
            if (isUtc) {
                dt = QDateTime(dt.date(), dt.time(), QTimeZone::UTC).toLocalTime();
            }
            outDt = dt;
            return true;
        }
    }
    return false;
}
} // namespace

CalendarController::CalendarController(QObject *parent)
    : QObject(parent)
    , m_calendarDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                    + QStringLiteral("/dynamic-island/calendars"))
    , m_today(QDate::currentDate())
{
    QDir().mkpath(m_calendarDir);

    // Detect KHolidays region matching the system locale.
    const QString lang = QLocale::system().name();
    m_holidayRegion = KHolidays::HolidayRegion::defaultRegionCode(
        QLocale::territoryToCode(QLocale::system().territory()), lang);
    if (m_holidayRegion.isEmpty()) {
        m_holidayRegion = QStringLiteral("us_en-us");
    }

    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &CalendarController::reload);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &CalendarController::reload);

    m_upcomingTimer.setInterval(30000);
    connect(&m_upcomingTimer, &QTimer::timeout, this, &CalendarController::updateUpcoming);

    m_midnightTimer.setSingleShot(true);
    connect(&m_midnightTimer, &QTimer::timeout, this, [this]() {
        m_today = QDate::currentDate();
        emit dayChanged();
        updateUpcoming();
        scheduleMidnightRollover();
    });

    if (m_enabled) {
        reload();
        m_upcomingTimer.start();
    }
    scheduleMidnightRollover();
}

void CalendarController::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    emit enabledChanged();
    if (m_enabled) {
        reload();
        m_upcomingTimer.start();
    } else {
        m_upcomingTimer.stop();
        m_events.clear();
        m_hasUpcoming = false;
        emit eventsChanged();
        emit upcomingChanged();
    }
}

void CalendarController::setExtraPaths(const QStringList &paths)
{
    if (m_extraPaths == paths) {
        return;
    }
    m_extraPaths = paths;
    emit sourcesChanged();
    if (m_enabled) {
        reload();
    }
}

void CalendarController::setUpcomingWindowMinutes(int minutes)
{
    const int clamped = std::clamp(minutes, 1, 120);
    if (m_upcomingWindowMinutes == clamped) {
        return;
    }
    m_upcomingWindowMinutes = clamped;
    emit settingsChanged();
    updateUpcoming();
}

void CalendarController::setShowWeekNumbers(bool show)
{
    if (m_showWeekNumbers == show) {
        return;
    }
    m_showWeekNumbers = show;
    emit settingsChanged();
}

void CalendarController::refreshWatcher()
{
    if (!m_watcher.directories().isEmpty()) {
        m_watcher.removePaths(m_watcher.directories());
    }
    if (!m_watcher.files().isEmpty()) {
        m_watcher.removePaths(m_watcher.files());
    }
    if (QDir(m_calendarDir).exists()) {
        m_watcher.addPath(m_calendarDir);
    }
    for (const QString &p : std::as_const(m_extraPaths)) {
        if (QFileInfo::exists(p)) {
            m_watcher.addPath(p);
        }
    }
}

void CalendarController::reload()
{
    m_events.clear();
    if (!m_enabled) {
        emit eventsChanged();
        return;
    }

    QStringList files;
    const QDir dir(m_calendarDir);
    if (dir.exists()) {
        const auto entries = dir.entryInfoList({QStringLiteral("*.ics")}, QDir::Files | QDir::Readable);
        for (const QFileInfo &fi : entries) {
            files.append(fi.absoluteFilePath());
        }
    }
    for (const QString &p : std::as_const(m_extraPaths)) {
        const QFileInfo fi(p);
        if (fi.isFile() && fi.isReadable()) {
            files.append(fi.absoluteFilePath());
        } else if (fi.isDir()) {
            const auto entries = QDir(p).entryInfoList({QStringLiteral("*.ics")}, QDir::Files | QDir::Readable);
            for (const QFileInfo &sub : entries) {
                files.append(sub.absoluteFilePath());
            }
        }
    }

    for (const QString &f : std::as_const(files)) {
        parseIcsFile(f);
    }

    refreshWatcher();
    emit eventsChanged();
    updateUpcoming();
}

void CalendarController::parseIcsFile(const QString &filePath)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    // Unfold RFC 5545 folded lines (leading space/tab continues previous line).
    QStringList lines;
    QTextStream ts(&f);
    while (!ts.atEnd()) {
        const QString raw = ts.readLine();
        if (!raw.isEmpty() && (raw.startsWith(QLatin1Char(' ')) || raw.startsWith(QLatin1Char('\t')))) {
            if (!lines.isEmpty()) {
                lines.last().append(raw.mid(1));
            }
        } else {
            lines.append(raw);
        }
    }

    QString calName = QFileInfo(filePath).baseName();
    QString calColor = QStringLiteral("#38BDF8");
    bool inEvent = false;
    CalendarEvent cur;

    for (const QString &line : std::as_const(lines)) {
        if (line.compare(QStringLiteral("BEGIN:VEVENT"), Qt::CaseInsensitive) == 0) {
            inEvent = true;
            cur = CalendarEvent{};
            cur.calendarName = calName;
            cur.colorHex = calColor;
            continue;
        }
        if (line.compare(QStringLiteral("END:VEVENT"), Qt::CaseInsensitive) == 0) {
            if (inEvent && cur.start.isValid() && !cur.summary.isEmpty()) {
                if (!cur.end.isValid()) {
                    cur.end = cur.allDay ? cur.start.addDays(1) : cur.start.addSecs(3600);
                }
                m_events.append(cur);
            }
            inEvent = false;
            continue;
        }

        const int colon = line.indexOf(QLatin1Char(':'));
        if (colon <= 0) {
            continue;
        }
        const QString left = line.left(colon);
        const QString value = line.mid(colon + 1);
        const int semi = left.indexOf(QLatin1Char(';'));
        const QString key = (semi >= 0 ? left.left(semi) : left).toUpper();
        const QString params = semi >= 0 ? left.mid(semi + 1) : QString();

        if (!inEvent) {
            if (key == QLatin1String("X-WR-CALNAME")) {
                calName = unescapeIcsText(value);
            } else if (key == QLatin1String("X-APPLE-CALENDAR-COLOR") || key == QLatin1String("COLOR")) {
                const QColor c(value.trimmed());
                if (c.isValid()) {
                    calColor = c.name();
                }
            }
            continue;
        }

        if (key == QLatin1String("UID")) {
            cur.uid = value.trimmed();
        } else if (key == QLatin1String("SUMMARY")) {
            cur.summary = unescapeIcsText(value);
        } else if (key == QLatin1String("LOCATION")) {
            cur.location = unescapeIcsText(value);
        } else if (key == QLatin1String("DTSTART")) {
            parseIcsDateTime(params, value, cur.start, cur.allDay);
        } else if (key == QLatin1String("DTEND")) {
            bool ignored = false;
            parseIcsDateTime(params, value, cur.end, ignored);
        } else if (key == QLatin1String("RRULE")) {
            cur.rrule = value.toUpper();
        }
    }
}

bool CalendarController::occursOnDate(const CalendarEvent &ev, const QDate &date) const
{
    const QDate startDate = ev.start.date();
    const QDate endDate = ev.allDay ? ev.end.date().addDays(-1) : ev.end.date();
    if (date >= startDate && date <= std::max(startDate, endDate)) {
        return true;
    }
    if (date < startDate || ev.rrule.isEmpty()) {
        return false;
    }
    if (ev.rrule.contains(QStringLiteral("FREQ=DAILY"))) {
        return true;
    }
    if (ev.rrule.contains(QStringLiteral("FREQ=WEEKLY"))) {
        return date.dayOfWeek() == startDate.dayOfWeek();
    }
    if (ev.rrule.contains(QStringLiteral("FREQ=YEARLY"))) {
        return date.month() == startDate.month() && date.day() == startDate.day();
    }
    return false;
}

QVariantList CalendarController::eventsForDay(int year, int month, int day) const
{
    const QDate target(year, month, day);
    if (!target.isValid()) {
        return {};
    }

    QVector<CalendarEvent> matching;
    for (const CalendarEvent &ev : m_events) {
        if (occursOnDate(ev, target)) {
            matching.append(ev);
        }
    }

    std::sort(matching.begin(), matching.end(), [](const CalendarEvent &a, const CalendarEvent &b) {
        if (a.allDay != b.allDay) {
            return a.allDay; // all-day events pinned at top
        }
        return a.start.time() < b.start.time();
    });

    QVariantList out;
    out.reserve(matching.size());
    for (const CalendarEvent &ev : matching) {
        QVariantMap m;
        m.insert(QStringLiteral("title"), ev.summary);
        m.insert(QStringLiteral("location"), ev.location);
        m.insert(QStringLiteral("calendar"), ev.calendarName);
        m.insert(QStringLiteral("color"), ev.colorHex);
        m.insert(QStringLiteral("allDay"), ev.allDay);
        m.insert(QStringLiteral("time"),
                 ev.allDay ? QStringLiteral("All day") : ev.start.time().toString(QStringLiteral("h:mm AP")));
        m.insert(QStringLiteral("hour"), ev.start.time().hour());
        m.insert(QStringLiteral("minute"), ev.start.time().minute());
        out.append(m);
    }
    return out;
}

QStringList CalendarController::dotColorsForDay(int year, int month, int day) const
{
    const QDate target(year, month, day);
    if (!target.isValid()) {
        return {};
    }
    QStringList colors;
    for (const CalendarEvent &ev : m_events) {
        if (occursOnDate(ev, target) && !colors.contains(ev.colorHex)) {
            colors.append(ev.colorHex);
            if (colors.size() >= 3) {
                break;
            }
        }
    }
    return colors;
}

QStringList CalendarController::holidaysForDay(int year, int month, int day) const
{
    const QDate target(year, month, day);
    if (!target.isValid() || m_holidayRegion.isEmpty()) {
        return {};
    }
    const KHolidays::HolidayRegion region(m_holidayRegion);
    if (!region.isValid()) {
        return {};
    }
    const KHolidays::Holiday::List holidays = region.rawHolidaysWithAstroSeasons(target);
    QStringList names;
    for (const KHolidays::Holiday &h : holidays) {
        if (!h.name().isEmpty() && !names.contains(h.name())) {
            names.append(h.name());
        }
    }
    return names;
}

int CalendarController::weekNumberFor(int year, int month, int day) const
{
    const QDate d(year, month, day);
    return d.isValid() ? d.weekNumber() : 0;
}

void CalendarController::updateUpcoming()
{
    const QDateTime now = QDateTime::currentDateTime();
    int bestMins = m_upcomingWindowMinutes + 1;
    const CalendarEvent *best = nullptr;

    for (const CalendarEvent &ev : std::as_const(m_events)) {
        if (ev.allDay || !occursOnDate(ev, now.date())) {
            continue;
        }
        const QDateTime evStart(now.date(), ev.start.time());
        const qint64 secs = now.secsTo(evStart);
        if (secs >= 0) {
            const int mins = static_cast<int>((secs + 59) / 60);
            if (mins <= m_upcomingWindowMinutes && mins < bestMins) {
                bestMins = mins;
                best = &ev;
            }
        }
    }

    const bool found = (best != nullptr);
    const QString title = found ? best->summary : QString();
    const QString color = found ? best->colorHex : QStringLiteral("#FF3B30");
    const QString countdown = found
        ? (bestMins == 0 ? QStringLiteral("now") : QStringLiteral("in %1 min").arg(bestMins))
        : QString();

    if (m_hasUpcoming != found || m_upcomingTitle != title
        || m_upcomingCountdown != countdown || m_upcomingMinutes != (found ? bestMins : -1)) {
        m_hasUpcoming = found;
        m_upcomingTitle = title;
        m_upcomingCountdown = countdown;
        m_upcomingColor = color;
        m_upcomingMinutes = found ? bestMins : -1;
        emit upcomingChanged();
    }
}

void CalendarController::scheduleMidnightRollover()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime nextMidnight(now.date().addDays(1), QTime(0, 0, 2));
    const qint64 ms = std::max<qint64>(1000, now.msecsTo(nextMidnight));
    m_midnightTimer.start(static_cast<int>(std::min<qint64>(ms, INT_MAX)));
}
