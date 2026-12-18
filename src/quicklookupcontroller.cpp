#include "quicklookupcontroller.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {

constexpr int kRequestTimeoutMs = 10000;
constexpr int kMaxRecents = 10;
const QByteArray kUserAgent("DynamicIsland-Linux/0.2");

QString encodeWikiTitle(const QString &query)
{
    QString normalized = query.trimmed();
    normalized.replace(QLatin1Char(' '), QLatin1Char('_'));
    return QString::fromUtf8(QUrl::toPercentEncoding(normalized));
}

} // namespace

QuickLookupController::QuickLookupController(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

QuickLookupController::~QuickLookupController()
{
    abortActiveReply();
}

void QuickLookupController::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }

    m_enabled = enabled;
    if (!m_enabled) {
        abortActiveReply();
        setLoading(false);
    }
    Q_EMIT enabledChanged();
}

void QuickLookupController::search(const QString &q)
{
    if (!m_enabled) {
        return;
    }

    const QString trimmed = q.trimmed();
    if (trimmed.isEmpty()) {
        clear();
        return;
    }

    abortActiveReply();
    const quint64 generation = ++m_requestGeneration;

    setQuery(trimmed);
    addRecent(trimmed);
    setResult(QString(), QString(), QString());
    setError(QString());
    setLoading(true);

    startProviderRequest(Provider::Wiktionary, trimmed, generation);
}

void QuickLookupController::clear()
{
    abortActiveReply();
    ++m_requestGeneration;
    setLoading(false);
    setQuery(QString());
    setResult(QString(), QString(), QString());
    setError(QString());
}

void QuickLookupController::startProviderRequest(Provider provider,
                                                 const QString &query,
                                                 quint64 generation)
{
    if (!m_enabled || generation != m_requestGeneration) {
        return;
    }

    QUrl url;
    switch (provider) {
    case Provider::Wiktionary:
        url = QUrl(QStringLiteral("https://en.wiktionary.org/api/rest_v1/page/summary/%1")
                       .arg(encodeWikiTitle(query)));
        break;
    case Provider::DictionaryApi:
        url = QUrl(QStringLiteral("https://api.dictionaryapi.dev/api/v2/entries/en/%1")
                       .arg(QString::fromUtf8(QUrl::toPercentEncoding(query))));
        break;
    case Provider::Wikipedia:
        url = QUrl(QStringLiteral("https://en.wikipedia.org/api/rest_v1/page/summary/%1")
                       .arg(encodeWikiTitle(query)));
        break;
    }

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(kRequestTimeoutMs);

    QNetworkReply *reply = m_nam->get(request);
    m_activeReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply, provider, query, generation]() {
        handleReply(reply, provider, query, generation);
    });
}

void QuickLookupController::handleReply(QNetworkReply *reply,
                                        Provider provider,
                                        const QString &query,
                                        quint64 generation)
{
    if (m_activeReply == reply) {
        m_activeReply = nullptr;
    }
    reply->deleteLater();

    if (generation != m_requestGeneration || !m_enabled) {
        return;
    }

    if (reply->error() != QNetworkReply::NoError) {
        fallbackOrFail(provider, query, generation);
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        fallbackOrFail(provider, query, generation);
        return;
    }

    QString outTitle;
    QString outSummary;
    QString outSource;

    if (provider == Provider::Wiktionary || provider == Provider::Wikipedia) {
        if (!doc.isObject()) {
            fallbackOrFail(provider, query, generation);
            return;
        }
        const QJsonObject obj = doc.object();
        const QString type = obj.value(QStringLiteral("type")).toString();
        const QString extract = obj.value(QStringLiteral("extract")).toString().trimmed();
        if (extract.isEmpty() || type == QLatin1String("no-extract")) {
            fallbackOrFail(provider, query, generation);
            return;
        }
        outTitle = obj.value(QStringLiteral("title")).toString().trimmed();
        if (outTitle.isEmpty()) {
            outTitle = query;
        }
        outSummary = extract;
        outSource = provider == Provider::Wiktionary
            ? QStringLiteral("Wiktionary")
            : QStringLiteral("Wikipedia");
    } else {
        // DictionaryAPI v2 returns a JSON array of entry objects.
        if (!doc.isArray() || doc.array().isEmpty() || !doc.array().first().isObject()) {
            fallbackOrFail(provider, query, generation);
            return;
        }
        const QJsonObject entry = doc.array().first().toObject();
        const QJsonArray meanings = entry.value(QStringLiteral("meanings")).toArray();
        QString definition;
        QString partOfSpeech;

        for (const QJsonValue &meaningVal : meanings) {
            if (!meaningVal.isObject()) {
                continue;
            }
            const QJsonObject meaning = meaningVal.toObject();
            const QJsonArray defs = meaning.value(QStringLiteral("definitions")).toArray();
            if (!defs.isEmpty() && defs.first().isObject()) {
                const QString text = defs.first().toObject().value(QStringLiteral("definition")).toString().trimmed();
                if (!text.isEmpty()) {
                    partOfSpeech = meaning.value(QStringLiteral("partOfSpeech")).toString().trimmed();
                    definition = text;
                    break;
                }
            }
        }

        if (definition.isEmpty()) {
            fallbackOrFail(provider, query, generation);
            return;
        }

        outTitle = entry.value(QStringLiteral("word")).toString().trimmed();
        if (outTitle.isEmpty()) {
            outTitle = query;
        }
        outSummary = partOfSpeech.isEmpty()
            ? definition
            : QStringLiteral("(%1) %2").arg(partOfSpeech, definition);
        outSource = QStringLiteral("Dictionary");
    }

    setResult(outTitle, outSummary, outSource);
    setError(QString());
    setLoading(false);
}

void QuickLookupController::fallbackOrFail(Provider failedProvider,
                                           const QString &query,
                                           quint64 generation)
{
    if (failedProvider == Provider::Wiktionary) {
        startProviderRequest(Provider::DictionaryApi, query, generation);
        return;
    }
    if (failedProvider == Provider::DictionaryApi) {
        startProviderRequest(Provider::Wikipedia, query, generation);
        return;
    }

    setResult(QString(), QString(), QString());
    setError(QStringLiteral("No result found"));
    setLoading(false);
}

void QuickLookupController::addRecent(const QString &query)
{
    QStringList updated = m_recents;
    updated.removeAll(query);
    updated.prepend(query);
    while (updated.size() > kMaxRecents) {
        updated.removeLast();
    }
    if (updated != m_recents) {
        m_recents = updated;
        Q_EMIT recentsChanged();
    }
}

void QuickLookupController::abortActiveReply()
{
    if (m_activeReply) {
        QNetworkReply *reply = m_activeReply;
        m_activeReply = nullptr;
        reply->abort();
        reply->deleteLater();
    }
}

void QuickLookupController::setLoading(bool loading)
{
    if (m_loading == loading) {
        return;
    }
    m_loading = loading;
    Q_EMIT loadingChanged();
}

void QuickLookupController::setQuery(const QString &query)
{
    if (m_query == query) {
        return;
    }
    m_query = query;
    Q_EMIT queryChanged();
}

void QuickLookupController::setResult(const QString &title,
                                      const QString &summary,
                                      const QString &source)
{
    if (m_title == title && m_summary == summary && m_source == source) {
        return;
    }
    m_title = title;
    m_summary = summary;
    m_source = source;
    Q_EMIT resultChanged();
}

void QuickLookupController::setError(const QString &error)
{
    if (m_error == error) {
        return;
    }
    m_error = error;
    Q_EMIT errorChanged();
}
