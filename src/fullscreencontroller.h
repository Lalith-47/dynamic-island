#pragma once

#include <QObject>
#include <QString>

class QDBusVirtualObject;
class FullscreenController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)

public:
    explicit FullscreenController(QObject *parent = nullptr);
    ~FullscreenController() override;

    bool active() const { return m_active; }

    void setActive(bool active);

Q_SIGNALS:
    void activeChanged();

private:
    void installWatcher();

    bool m_active = false;
    QDBusVirtualObject *m_hook = nullptr;
    QString m_scriptPath;
};
