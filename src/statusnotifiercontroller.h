#pragma once

#include <QObject>
#include <QVariantList>

class QTimer;

/**
 * Enumerates StatusNotifierItems (the system-tray icons) published on the
 * session bus, so the island can show the same status/notification grid as
 * Plasma's tray. Selecting an item activates it.
 */
class StatusNotifierController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)

public:
    explicit StatusNotifierController(QObject *parent = nullptr);

    QVariantList items() const { return m_items; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void activate(int index);
    Q_INVOKABLE void openNotificationSettings();

Q_SIGNALS:
    void itemsChanged();

private slots:
    void scheduleRefresh();

private:
    void loadItems();

    QTimer *m_timer = nullptr;
    QTimer *m_refreshTimer = nullptr;
    QVariantList m_items;
};
