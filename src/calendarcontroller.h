#pragma once

#include <QDate>
#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

struct CalendarEvent {
    QString uid;
    QString summary;
    QString location;
    QString calendarName;
    QString colorHex;
    QDateTime start;
    QDateTime end;
    bool allDay = false;
    QString rrule; // FREQ=DAILY|WEEKLY|YEARLY
};

class CalendarController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(QString calendarDir READ calendarDir CONSTANT)
    Q_PROPERTY(QStringList extraPaths READ extraPaths WRITE setExtraPaths NOTIFY sourcesChanged)
    Q_PROPERTY(int upcomingWindowMinutes READ upcomingWindowMinutes WRITE setUpcomingWindowMinutes NOTIFY settingsChanged)
    Q_PROPERTY(bool showWeekNumbers READ showWeekNumbers WRITE setShowWeekNumbers NOTIFY settingsChanged)
    Q_PROPERTY(QString holidayRegion READ holidayRegion NOTIFY sourcesChanged)
    Q_PROPERTY(int eventCount READ eventCount NOTIFY eventsChanged)
    Q_PROPERTY(bool hasUpcoming READ hasUpcoming NOTIFY upcomingChanged)
    Q_PROPERTY(QString upcomingTitle READ upcomingTitle NOTIFY upcomingChanged)
    Q_PROPERTY(QString upcomingCountdown READ upcomingCountdown NOTIFY upcomingChanged)
    Q_PROPERTY(QString upcomingColor READ upcomingColor NOTIFY upcomingChanged)
    Q_PROPERTY(int upcomingMinutes READ upcomingMinutes NOTIFY upcomingChanged)
    Q_PROPERTY(QDate today READ today NOTIFY dayChanged)

public:
    explicit CalendarController(QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    QString calendarDir() const { return m_calendarDir; }
    QStringList extraPaths() const { return m_extraPaths; }
    void setExtraPaths(const QStringList &paths);

    int upcomingWindowMinutes() const { return m_upcomingWindowMinutes; }
    void setUpcomingWindowMinutes(int minutes);

    bool showWeekNumbers() const { return m_showWeekNumbers; }
    void setShowWeekNumbers(bool show);

    QString holidayRegion() const { return m_holidayRegion; }
    int eventCount() const { return m_events.size(); }

    bool hasUpcoming() const { return m_hasUpcoming; }
    QString upcomingTitle() const { return m_upcomingTitle; }
    QString upcomingCountdown() const { return m_upcomingCountdown; }
    QString upcomingColor() const { return m_upcomingColor; }
    int upcomingMinutes() const { return m_upcomingMinutes; }
    QDate today() const { return m_today; }

    Q_INVOKABLE void reload();
    Q_INVOKABLE QVariantList eventsForDay(int year, int month, int day) const;
    Q_INVOKABLE QStringList dotColorsForDay(int year, int month, int day) const;
    Q_INVOKABLE QStringList holidaysForDay(int year, int month, int day) const;
    Q_INVOKABLE int weekNumberFor(int year, int month, int day) const;

signals:
    void enabledChanged();
    void sourcesChanged();
    void settingsChanged();
    void eventsChanged();
    void upcomingChanged();
    void dayChanged();

private:
    void parseIcsFile(const QString &filePath);
    void updateUpcoming();
    void scheduleMidnightRollover();
    bool occursOnDate(const CalendarEvent &ev, const QDate &date) const;
    void refreshWatcher();

    bool m_enabled = true;
    QString m_calendarDir;
    QStringList m_extraPaths;
    int m_upcomingWindowMinutes = 15;
    bool m_showWeekNumbers = false;
    QString m_holidayRegion;
    QDate m_today;

    QVector<CalendarEvent> m_events;
    bool m_hasUpcoming = false;
    QString m_upcomingTitle;
    QString m_upcomingCountdown;
    QString m_upcomingColor = QStringLiteral("#FF3B30");
    int m_upcomingMinutes = -1;

    QFileSystemWatcher m_watcher;
    QTimer m_upcomingTimer;
    QTimer m_midnightTimer;
};
