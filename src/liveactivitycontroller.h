#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#include <memory>

class LiveActivityBusHook;

/**
 * Developer Live Activities controller for Dynamic Island.
 * Exposes a D-Bus virtual object at /Activities on org.kde.DynamicIsland
 * with interface org.kde.DynamicIsland.Activities.
 */
class LiveActivityController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList activities READ activities NOTIFY activitiesChanged)
    Q_PROPERTY(int count READ count NOTIFY activitiesChanged)
    Q_PROPERTY(bool hasActive READ hasActive NOTIFY activitiesChanged)

public:
    explicit LiveActivityController(QObject *parent = nullptr);
    ~LiveActivityController() override;

    QVariantList activities() const;
    int count() const { return static_cast<int>(m_entries.size()); }
    bool hasActive() const { return !m_entries.isEmpty(); }

    Q_INVOKABLE bool push(const QString &id,
                          const QString &title,
                          double progress,
                          const QString &icon = {});
    Q_INVOKABLE bool update(const QString &id,
                            const QString &title,
                            double progress);
    Q_INVOKABLE bool dismiss(const QString &id);
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void activitiesChanged();

private:
    friend class LiveActivityBusHook;

    struct ActivityEntry {
        QString id;
        QString title;
        double progress = -1.0; // 0.0..1.0 or -1.0 (indeterminate)
        QString icon;
        qint64 updatedMs = 0;
    };

    void registerDBusObject();
    int indexOfId(const QString &id) const;

    static bool isValidId(const QString &id);
    static QString truncateString(const QString &value, int maxLen);
    static double normalizeProgress(double progress);

    QList<ActivityEntry> m_entries;
    std::unique_ptr<LiveActivityBusHook> m_busHook;
};
