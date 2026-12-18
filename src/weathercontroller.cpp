#include "weathercontroller.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTime>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

namespace {

constexpr int kRefreshIntervalMs = 30 * 60 * 1000;
constexpr int kRequestTimeoutMs = 10000;
constexpr int kMaxHourlySlots = 6;
const QByteArray kUserAgent("DynamicIsland-Linux/0.2");

} // namespace

WeatherController::WeatherController(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
    , m_refreshTimer(new QTimer(this))
{
    m_refreshTimer->setInterval(kRefreshIntervalMs);
    m_refreshTimer->setSingleShot(false);
    connect(m_refreshTimer, &QTimer::timeout, this, &WeatherController::refresh);

    // Load persisted opt-in state (strictly OFF by default if never enabled).
    KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"));
    KConfigGroup grp = cfg->group(QStringLiteral("Weather"));
    m_city = grp.readEntry(QStringLiteral("city"), QString()).trimmed();
    m_enabled = grp.readEntry(QStringLiteral("enabled"), false);
    if (m_enabled) {
        m_refreshTimer->start();
        QTimer::singleShot(1500, this, &WeatherController::refresh);
    }
}

WeatherController::~WeatherController()
{
    abortActiveReply();
}

void WeatherController::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }

    m_enabled = enabled;
    {
        KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"));
        KConfigGroup grp = cfg->group(QStringLiteral("Weather"));
        grp.writeEntry(QStringLiteral("enabled"), m_enabled);
        cfg->syncNow();
    }
    Q_EMIT enabledChanged();

    if (m_enabled) {
        m_refreshTimer->start();
        refresh();
    } else {
        m_refreshTimer->stop();
        abortActiveReply();
        setLoading(false);
    }
}

void WeatherController::setCity(const QString &city)
{
    const QString trimmed = city.trimmed();
    if (m_city == trimmed) {
        return;
    }

    m_city = trimmed;
    {
        KSharedConfig::Ptr cfg = KSharedConfig::openConfig(QStringLiteral("dynamicislandrc"));
        KConfigGroup grp = cfg->group(QStringLiteral("Weather"));
        grp.writeEntry(QStringLiteral("city"), m_city);
        cfg->syncNow();
    }
    Q_EMIT cityChanged();

    if (m_enabled) {
        refresh();
    }
}

void WeatherController::refresh()
{
    if (!m_enabled) {
        return;
    }

    abortActiveReply();
    const quint64 generation = ++m_requestGeneration;

    const QString encodedCity = m_city.isEmpty()
        ? QString()
        : QString::fromUtf8(QUrl::toPercentEncoding(m_city));
    const QUrl url(QStringLiteral("https://wttr.in/%1?format=j1").arg(encodedCity));

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(kRequestTimeoutMs);

    setError(QString());
    setLoading(true);

    QNetworkReply *reply = m_nam->get(request);
    m_activeReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply, generation]() {
        if (m_activeReply == reply) {
            m_activeReply = nullptr;
        }
        reply->deleteLater();

        if (generation != m_requestGeneration || !m_enabled) {
            return;
        }

        if (reply->error() != QNetworkReply::NoError) {
            setError(reply->errorString());
            setLoading(false);
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            setError(QStringLiteral("Invalid weather response"));
            setLoading(false);
            return;
        }

        const QJsonObject root = doc.object();
        const QJsonArray currentArray = root.value(QStringLiteral("current_condition")).toArray();
        if (currentArray.isEmpty() || !currentArray.first().isObject()) {
            setError(QStringLiteral("Missing current weather data"));
            setLoading(false);
            return;
        }

        const QJsonObject current = currentArray.first().toObject();
        m_tempC = current.value(QStringLiteral("temp_C")).toString();
        m_feelsLikeC = current.value(QStringLiteral("FeelsLikeC")).toString();
        m_humidity = current.value(QStringLiteral("humidity")).toString();
        m_windKmph = current.value(QStringLiteral("windspeedKmph")).toString();
        m_condition = firstValue(current, QStringLiteral("weatherDesc"));

        QString location;
        const QJsonArray areaArray = root.value(QStringLiteral("nearest_area")).toArray();
        if (!areaArray.isEmpty() && areaArray.first().isObject()) {
            location = firstValue(areaArray.first().toObject(), QStringLiteral("areaName"));
        }
        m_locationName = !location.isEmpty() ? location : m_city;

        QVariantList hourlyList;
        const QJsonArray weatherDays = root.value(QStringLiteral("weather")).toArray();
        const int currentHourCode = QTime::currentTime().hour() * 100;

        for (int dayIdx = 0; dayIdx < weatherDays.size() && hourlyList.size() < kMaxHourlySlots; ++dayIdx) {
            const QJsonArray slotsArray = weatherDays.at(dayIdx).toObject()
                .value(QStringLiteral("hourly")).toArray();
            for (const QJsonValue &slotVal : slotsArray) {
                if (hourlyList.size() >= kMaxHourlySlots) {
                    break;
                }
                if (!slotVal.isObject()) {
                    continue;
                }
                const QJsonObject slotObj = slotVal.toObject();
                const QString rawTime = slotObj.value(QStringLiteral("time")).toString();
                if (dayIdx == 0 && rawTime.toInt() < currentHourCode) {
                    continue;
                }

                QVariantMap entry;
                entry.insert(QStringLiteral("time"), formatWttrTime(rawTime));
                entry.insert(QStringLiteral("tempC"), slotObj.value(QStringLiteral("tempC")).toString());
                entry.insert(QStringLiteral("condition"), firstValue(slotObj, QStringLiteral("weatherDesc")));
                hourlyList.append(entry);
            }
        }
        m_hourly = hourlyList;

        setError(QString());
        Q_EMIT weatherChanged();
        setLoading(false);
    });
}

void WeatherController::abortActiveReply()
{
    if (m_activeReply) {
        QNetworkReply *reply = m_activeReply;
        m_activeReply = nullptr;
        reply->abort();
        reply->deleteLater();
    }
}

void WeatherController::setLoading(bool loading)
{
    if (m_loading == loading) {
        return;
    }
    m_loading = loading;
    Q_EMIT loadingChanged();
}

void WeatherController::setError(const QString &error)
{
    if (m_error == error) {
        return;
    }
    m_error = error;
    Q_EMIT errorChanged();
}

QString WeatherController::formatWttrTime(const QString &rawTime)
{
    const int code = rawTime.toInt();
    const int hour = code / 100;
    const int minute = code % 100;
    return QStringLiteral("%1:%2")
        .arg(hour, 2, 10, QLatin1Char('0'))
        .arg(minute, 2, 10, QLatin1Char('0'));
}

QString WeatherController::firstValue(const QJsonObject &obj, const QString &arrayKey)
{
    const QJsonArray arr = obj.value(arrayKey).toArray();
    if (!arr.isEmpty() && arr.first().isObject()) {
        return arr.first().toObject().value(QStringLiteral("value")).toString().trimmed();
    }
    return QString();
}
