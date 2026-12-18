#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class QTimer;

/**
 * Battery state (UPower), the active power profile (PowerDevil) and
 * sleep/idle inhibitors (PowerDevil PolicyAgent).
 */
class PowerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasBattery READ hasBattery NOTIFY batteryChanged)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY batteryChanged)
    Q_PROPERTY(int batteryHealth READ batteryHealth NOTIFY batteryChanged)
    Q_PROPERTY(bool charging READ charging NOTIFY batteryChanged)
    Q_PROPERTY(QString batteryState READ batteryState NOTIFY batteryChanged)
    Q_PROPERTY(QString batteryIcon READ batteryIcon NOTIFY batteryChanged)
    Q_PROPERTY(QString timeRemaining READ timeRemaining NOTIFY batteryChanged)
    Q_PROPERTY(QString chargeHint READ chargeHint NOTIFY batteryChanged)
    Q_PROPERTY(QString profile READ profile NOTIFY profileChanged)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY profileChanged)
    Q_PROPERTY(bool manualBlock READ manualBlock NOTIFY manualBlockChanged)
    Q_PROPERTY(QVariantList inhibitors READ inhibitors NOTIFY inhibitorsChanged)
    Q_PROPERTY(int chargeLimitThreshold READ chargeLimitThreshold NOTIFY chargeLimitThresholdChanged)
    Q_PROPERTY(QString chargeLimitCommand READ chargeLimitCommand WRITE setChargeLimitCommand NOTIFY chargeLimitCommandChanged)
    Q_PROPERTY(bool tlpActive READ tlpActive NOTIFY tlpActiveChanged)

public:
    explicit PowerController(QObject *parent = nullptr);
    ~PowerController() override;

    bool hasBattery() const { return m_hasBattery; }
    int batteryPercent() const { return m_batteryPercent; }
    int batteryHealth() const { return m_batteryHealth; }
    bool charging() const { return m_charging; }
    QString batteryState() const { return m_batteryState; }
    QString batteryIcon() const { return m_batteryIcon; }
    QString timeRemaining() const { return m_timeRemaining; }
    QString chargeHint() const { return m_chargeHint; }
    QString profile() const { return m_profile; }
    QStringList profiles() const { return m_profiles; }
    bool manualBlock() const { return m_manualCookie != 0; }
    QVariantList inhibitors() const { return m_inhibitors; }
    int chargeLimitThreshold() const { return m_chargeLimitThreshold; }
    QString chargeLimitCommand() const { return m_chargeLimitCommand; }
    void setChargeLimitCommand(const QString &command);
    bool tlpActive() const { return m_tlpActive; }

    Q_INVOKABLE void setProfile(const QString &profile);
    Q_INVOKABLE void setManualBlock(bool enabled);
    Q_INVOKABLE void unblockInhibitor(const QString &who, const QString &why);
    Q_INVOKABLE bool applyChargeLimit(int percent);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void openSettings();

Q_SIGNALS:
    void batteryChanged();
    void profileChanged();
    void manualBlockChanged();
    void inhibitorsChanged();
    void chargeLimitThresholdChanged();
    void chargeLimitCommandChanged();
    void tlpActiveChanged();
    void chargeLimitStatusChanged(const QString &status);

private slots:
    void onUPowerPropertiesChanged(const QString &interface, const QVariantMap &changed,
                                   const QStringList &invalidated);
    void onProfileChanged(const QString &profile);
    void onProfilesChanged(const QStringList &profiles);
    void onPolicyAgentChanged(const QString &interface, const QVariantMap &changed,
                              const QStringList &invalidated);

private:
    void readBattery();
    void readProfile();
    void readInhibitions();
    void readChargeLimitState();

    bool m_hasBattery = false;
    int m_batteryPercent = 0;
    int m_batteryHealth = 0;
    bool m_charging = false;
    QString m_batteryState;
    QString m_batteryIcon;
    QString m_timeRemaining;
    QString m_chargeHint;
    QString m_profile;
    QStringList m_profiles;
    QVariantList m_inhibitors;
    uint m_manualCookie = 0;
    int m_chargeLimitThreshold = -1;
    QString m_chargeLimitCommand;
    bool m_tlpActive = false;
};
