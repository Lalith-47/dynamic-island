#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class QJsonObject;
class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

/**
 * Opt-in weather controller backed by wttr.in JSON API.
 * Disabled by default; makes zero network requests and runs no timer while
 * enabled is false.
 */
class WeatherController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(QString city READ city WRITE setCity NOTIFY cityChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QString tempC READ tempC NOTIFY weatherChanged)
    Q_PROPERTY(QString feelsLikeC READ feelsLikeC NOTIFY weatherChanged)
    Q_PROPERTY(QString humidity READ humidity NOTIFY weatherChanged)
    Q_PROPERTY(QString windKmph READ windKmph NOTIFY weatherChanged)
    Q_PROPERTY(QString condition READ condition NOTIFY weatherChanged)
    Q_PROPERTY(QString locationName READ locationName NOTIFY weatherChanged)
    Q_PROPERTY(QVariantList hourly READ hourly NOTIFY weatherChanged)

public:
    explicit WeatherController(QObject *parent = nullptr);
    ~WeatherController() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    QString city() const { return m_city; }
    void setCity(const QString &city);

    bool loading() const { return m_loading; }
    QString error() const { return m_error; }
    QString tempC() const { return m_tempC; }
    QString feelsLikeC() const { return m_feelsLikeC; }
    QString humidity() const { return m_humidity; }
    QString windKmph() const { return m_windKmph; }
    QString condition() const { return m_condition; }
    QString locationName() const { return m_locationName; }
    QVariantList hourly() const { return m_hourly; }

    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void enabledChanged();
    void cityChanged();
    void loadingChanged();
    void errorChanged();
    void weatherChanged();

private:
    void abortActiveReply();
    void setLoading(bool loading);
    void setError(const QString &error);
    static QString formatWttrTime(const QString &rawTime);
    static QString firstValue(const QJsonObject &obj, const QString &arrayKey);

    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_activeReply = nullptr;
    QTimer *m_refreshTimer = nullptr;
    quint64 m_requestGeneration = 0;

    bool m_enabled = false;
    QString m_city;

    bool m_loading = false;
    QString m_error;
    QString m_tempC;
    QString m_feelsLikeC;
    QString m_humidity;
    QString m_windKmph;
    QString m_condition;
    QString m_locationName;
    QVariantList m_hourly;
};
