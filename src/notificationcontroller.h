#pragma once

#include <QObject>
#include <QString>

/**
 * "Do Not Disturb" for the island: holds a notification-server inhibition
 * while enabled and releases it when switched off.
 */
class NotificationController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(bool dnd READ dnd WRITE setDnd NOTIFY dndChanged)

public:
    explicit NotificationController(QObject *parent = nullptr);
    ~NotificationController() override;

    bool available() const { return m_available; }
    bool dnd() const { return m_dnd; }

    void setDnd(bool enabled);

    Q_INVOKABLE void openSettings();

Q_SIGNALS:
    void availableChanged();
    void dndChanged();

private slots:
    void updateAvailable();

private:

    bool m_available = false;
    bool m_dnd = false;
    uint m_cookie = 0;
};
