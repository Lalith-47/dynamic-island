#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

#include <memory>

class NotificationBusHook;

/**
 * Notification manager for Dynamic Island:
 * - Holds "Do Not Disturb" inhibition on org.freedesktop.Notifications.
 * - Captures incoming desktop notifications on the session D-Bus via
 *   BecomeMonitor (working alongside Plasma's notification daemon even when
 *   Plasma's System Tray is only on a secondary display), and registers as a
 *   fallback org.freedesktop.Notifications server if none is running.
 */
class NotificationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool servingDirect READ servingDirect NOTIFY availableChanged)
    Q_PROPERTY(bool allowServerFallback READ allowServerFallback WRITE setAllowServerFallback
               NOTIFY allowServerFallbackChanged)
    Q_PROPERTY(bool dnd READ dnd WRITE setDnd NOTIFY dndChanged)
    Q_PROPERTY(bool popupsDisabled READ popupsDisabled WRITE setPopupsDisabled
               NOTIFY popupsDisabledChanged)
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY itemsChanged)
    Q_PROPERTY(bool hasUnread READ hasUnread NOTIFY itemsChanged)
    Q_PROPERTY(uint pulseToken READ pulseToken NOTIFY notificationArrived)

public:
    explicit NotificationController(QObject *parent = nullptr);
    ~NotificationController() override;

    bool available() const { return m_available; }
    bool servingDirect() const { return m_servingDirect; }
    bool allowServerFallback() const { return m_allowServerFallback; }
    bool dnd() const { return m_dnd; }
    bool popupsDisabled() const { return m_popupsDisabled; }
    QVariantList items() const;
    int unreadCount() const { return m_unreadCount; }
    bool hasUnread() const { return m_unreadCount > 0; }
    uint pulseToken() const { return m_pulseToken; }

    void setAllowServerFallback(bool allow);
    void setDnd(bool enabled);
    void setPopupsDisabled(bool disabled);

    Q_INVOKABLE void markAllRead();
    Q_INVOKABLE void dismiss(uint id);
    Q_INVOKABLE void clearAll();
    Q_INVOKABLE void focusApp(uint id);
    Q_INVOKABLE void invokeAction(uint id, const QString &actionKey);
    Q_INVOKABLE void openSettings();

Q_SIGNALS:
    void availableChanged();
    void allowServerFallbackChanged();
    void dndChanged();
    void popupsDisabledChanged();
    void itemsChanged();
    void notificationArrived();

private slots:
    void updateAvailable();
    void onExternalClosed(uint externalId, uint reason);

private:
    friend class NotificationBusHook;

    struct NotificationEntry {
        uint id = 0;
        uint externalId = 0;
        QString appName;
        QString appIcon;
        QString iconData;
        QString desktopEntry;
        QString summary;
        QString body;
        int urgency = 1;
        QString timestamp;
        bool unread = true;
        QVariantList actions;
    };

    void setupMonitor();
    void tryRegisterFallbackServer();
    void applyPopupInhibition();
    uint handleIncomingNotify(const QString &appName,
                              uint replacesId,
                              const QString &appIcon,
                              const QString &summary,
                              const QString &body,
                              const QStringList &actions,
                              const QVariantMap &hints,
                              int expireTimeout,
                              bool fromMonitor);
    void handleCloseNotification(uint externalId);
    void emitServerSignal(const QString &member, const QList<QVariant> &args);
    void recomputeUnread();

    bool m_available = false;
    bool m_servingDirect = false;
    bool m_allowServerFallback = false;
    bool m_dnd = false;
    bool m_popupsDisabled = false;
    uint m_cookie = 0;
    uint m_popupCookie = 0;
    uint m_nextId = 1;
    uint m_nextExternalId = 1;
    uint m_pulseToken = 0;
    int m_unreadCount = 0;
    QList<NotificationEntry> m_entries;

    std::unique_ptr<NotificationBusHook> m_monitorHook;
    std::unique_ptr<NotificationBusHook> m_serverHook;
};
