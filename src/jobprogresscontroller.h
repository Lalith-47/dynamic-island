#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

/**
 * Watches Plasmashell's Unity LauncherEntry updates, which KIO jobs (including
 * file copies to USB drives) publish through org.kde.kuiserver.
 */
class JobProgressController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY stateChanged)
    Q_PROPERTY(int percent READ percent NOTIFY stateChanged)

public:
    explicit JobProgressController(QObject *parent = nullptr);

    bool active() const { return m_active; }
    int percent() const { return m_percent; }

    /** Focus the app running the job so its own dialog can be used. */
    Q_INVOKABLE void focusFileManager();

private slots:
    void onLauncherUpdate(const QString &application, const QVariantMap &properties);

Q_SIGNALS:
    void stateChanged();

private:
    bool m_active = false;
    int m_percent = 0;
    QString m_applicationKey;
};
