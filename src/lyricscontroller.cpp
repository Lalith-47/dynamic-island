#include "lyricscontroller.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUrl>
#include <QUrlQuery>
#include <QVariantMap>

#include <algorithm>

namespace {

constexpr qint64 kCacheExpiryMs = 90LL * 24LL * 60LL * 60LL * 1000LL;
constexpr int kRequestTimeoutMs = 10000;
const QByteArray kUserAgent("DynamicIsland-Linux/0.2");

struct CacheEntryInfo {
    QString path;
    qint64 sizeBytes = 0;
    qint64 lastAccessMs = 0;
    qint64 cachedAtMs = 0;
};

} // namespace

LyricsController::LyricsController(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
    refreshCacheStats();
}

LyricsController::~LyricsController()
{
    abortActiveReply();
}

void LyricsController::setEnabled(bool enabled)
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

void LyricsController::setSyncOffsetMs(int offsetMs)
{
    if (m_syncOffsetMs == offsetMs) {
        return;
    }
    m_syncOffsetMs = offsetMs;
    Q_EMIT syncOffsetMsChanged();
    if (!m_parsedLines.isEmpty()) {
        updatePosition(m_lastPositionMs);
    }
}

void LyricsController::setBtSyncOffsetMs(int offsetMs)
{
    if (m_btSyncOffsetMs == offsetMs) {
        return;
    }
    m_btSyncOffsetMs = offsetMs;
    Q_EMIT btSyncOffsetMsChanged();
    if (!m_parsedLines.isEmpty()) {
        updatePosition(m_lastPositionMs);
    }
}

void LyricsController::setBluetoothOutput(bool bluetooth)
{
    if (m_bluetoothOutput == bluetooth) {
        return;
    }
    m_bluetoothOutput = bluetooth;
    Q_EMIT bluetoothOutputChanged();
    if (!m_parsedLines.isEmpty()) {
        updatePosition(m_lastPositionMs);
    }
}

void LyricsController::setCacheLimitMb(int limitMb)
{
    const int normalized = normalizeCacheLimitMb(limitMb);
    if (m_cacheLimitMb == normalized) {
        return;
    }
    m_cacheLimitMb = normalized;
    Q_EMIT cacheLimitMbChanged();
    if (m_cacheLimitMb > 0) {
        pruneCacheIfNeeded();
    }
    refreshCacheStats();
}

void LyricsController::fetch(const QString &title,
                             const QString &artist,
                             const QString &album,
                             double durationSec)
{
    if (!m_enabled) {
        return;
    }

    const QString trimmedTitle = title.trimmed();
    const QString trimmedArtist = artist.trimmed();
    const QString trimmedAlbum = album.trimmed();
    const int roundedDuration = durationSec > 0.0 ? qRound(durationSec) : 0;

    if (trimmedTitle.isEmpty()) {
        clear();
        return;
    }

    abortActiveReply();
    const quint64 generation = ++m_requestGeneration;

    setError(QString());
    clearLyricsData();

    const QString cacheKey = makeCacheKey(trimmedTitle, trimmedArtist, trimmedAlbum, roundedDuration);
    if (m_cacheLimitMb > 0) {
        const QString cached = readFromCache(cacheKey);
        if (!cached.isEmpty()) {
            applySyncedLyrics(cached);
            setLoading(false);
            return;
        }
    }

    QUrl url(QStringLiteral("https://lrclib.net/api/get"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("track_name"), trimmedTitle);
    if (!trimmedArtist.isEmpty()) {
        query.addQueryItem(QStringLiteral("artist_name"), trimmedArtist);
    }
    if (!trimmedAlbum.isEmpty()) {
        query.addQueryItem(QStringLiteral("album_name"), trimmedAlbum);
    }
    if (roundedDuration > 0) {
        query.addQueryItem(QStringLiteral("duration"), QString::number(roundedDuration));
    }
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, kUserAgent);
    request.setRawHeader("Accept", "application/json");
    request.setTransferTimeout(kRequestTimeoutMs);

    setLoading(true);
    QNetworkReply *reply = m_nam->get(request);
    m_activeReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply, generation, cacheKey]() {
        if (m_activeReply == reply) {
            m_activeReply = nullptr;
        }
        reply->deleteLater();

        if (generation != m_requestGeneration || !m_enabled) {
            return;
        }

        const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError) {
            if (statusCode == 404) {
                setFound(false);
                setError(QString());
            } else {
                setFound(false);
                setError(reply->errorString());
            }
            setLoading(false);
            return;
        }

        const QByteArray payload = reply->readAll();
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            setFound(false);
            setError(QStringLiteral("Invalid lyrics response"));
            setLoading(false);
            return;
        }

        const QJsonObject obj = doc.object();
        const QString syncedLyrics = obj.value(QStringLiteral("syncedLyrics")).toString().trimmed();
        if (syncedLyrics.isEmpty()) {
            setFound(false);
            setError(QString());
            setLoading(false);
            return;
        }

        applySyncedLyrics(syncedLyrics);
        if (m_found && m_cacheLimitMb > 0) {
            writeToCache(cacheKey, syncedLyrics);
        }
        setLoading(false);
    });
}

void LyricsController::updatePosition(qint64 positionMs)
{
    m_lastPositionMs = positionMs;

    if (m_parsedLines.isEmpty()) {
        if (m_currentIndex != -1 || !m_currentLine.isEmpty()) {
            m_currentIndex = -1;
            m_currentLine.clear();
            Q_EMIT currentLineChanged();
        }
        return;
    }

    const qint64 effectiveMs = positionMs
        + static_cast<qint64>(m_syncOffsetMs)
        + (m_bluetoothOutput ? static_cast<qint64>(m_btSyncOffsetMs) : 0LL);

    auto it = std::upper_bound(m_parsedLines.cbegin(), m_parsedLines.cend(), effectiveMs,
                               [](qint64 pos, const LyricLine &line) {
                                   return pos < line.timeMs;
                               });

    int newIndex = -1;
    QString newLine;
    if (it != m_parsedLines.cbegin()) {
        --it;
        newIndex = static_cast<int>(it - m_parsedLines.cbegin());
        newLine = it->text;
    }

    if (m_currentIndex != newIndex || m_currentLine != newLine) {
        m_currentIndex = newIndex;
        m_currentLine = newLine;
        Q_EMIT currentLineChanged();
    }
}

void LyricsController::clear()
{
    abortActiveReply();
    ++m_requestGeneration;
    setLoading(false);
    setError(QString());
    clearLyricsData();
}

void LyricsController::clearCache()
{
    const QString dirPath = cacheDirPath();
    QDir dir(dirPath);
    if (dir.exists()) {
        const QStringList files = dir.entryList(QStringList{QStringLiteral("*.json")}, QDir::Files);
        for (const QString &fileName : files) {
            dir.remove(fileName);
        }
    }
    refreshCacheStats();
}

void LyricsController::refreshCacheStats()
{
    const QString dirPath = cacheDirPath();
    QDir dir(dirPath);
    qint64 totalBytes = 0;
    int count = 0;

    if (dir.exists()) {
        const QFileInfoList entries = dir.entryInfoList(QStringList{QStringLiteral("*.json")}, QDir::Files);
        count = static_cast<int>(entries.size());
        for (const QFileInfo &info : entries) {
            totalBytes += info.size();
        }
    }

    if (m_cacheBytes != totalBytes || m_cacheCount != count) {
        m_cacheBytes = totalBytes;
        m_cacheCount = count;
        Q_EMIT cacheStatsChanged();
    }
}

void LyricsController::abortActiveReply()
{
    if (m_activeReply) {
        QNetworkReply *reply = m_activeReply;
        m_activeReply = nullptr;
        reply->abort();
        reply->deleteLater();
    }
}

void LyricsController::setLoading(bool loading)
{
    if (m_loading == loading) {
        return;
    }
    m_loading = loading;
    Q_EMIT loadingChanged();
}

void LyricsController::setFound(bool found)
{
    if (m_found == found) {
        return;
    }
    m_found = found;
    Q_EMIT foundChanged();
}

void LyricsController::setError(const QString &error)
{
    if (m_error == error) {
        return;
    }
    m_error = error;
    Q_EMIT errorChanged();
}

void LyricsController::applySyncedLyrics(const QString &lrcText)
{
    const QList<LyricLine> parsed = parseLrc(lrcText);
    m_parsedLines = parsed;

    QVariantList list;
    list.reserve(parsed.size());
    for (const LyricLine &line : parsed) {
        QVariantMap map;
        map.insert(QStringLiteral("timeMs"), line.timeMs);
        map.insert(QStringLiteral("text"), line.text);
        list.append(map);
    }

    m_lines = list;
    Q_EMIT linesChanged();

    const bool hasLines = !m_parsedLines.isEmpty();
    setFound(hasLines);

    m_currentIndex = -1;
    m_currentLine.clear();
    Q_EMIT currentLineChanged();

    if (hasLines) {
        updatePosition(m_lastPositionMs);
    }
}

void LyricsController::clearLyricsData()
{
    const bool hadLines = !m_lines.isEmpty() || !m_parsedLines.isEmpty();
    const bool hadCurrent = m_currentIndex != -1 || !m_currentLine.isEmpty();

    m_parsedLines.clear();
    m_lines.clear();
    m_currentIndex = -1;
    m_currentLine.clear();

    if (hadLines) {
        Q_EMIT linesChanged();
    }
    if (hadCurrent) {
        Q_EMIT currentLineChanged();
    }
    setFound(false);
}

QList<LyricsController::LyricLine> LyricsController::parseLrc(const QString &lrcText)
{
    static const QRegularExpression kTimestampRe(
        QStringLiteral(R"(\[(\d{1,3}):(\d{2})(?:[.:](\d{1,3}))?\])"));

    QList<LyricLine> result;
    const QStringList rawLines = lrcText.split(QLatin1Char('\n'));

    for (const QString &rawLine : rawLines) {
        QString line = rawLine;
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }

        QList<qint64> timestamps;
        qsizetype lastMatchEnd = 0;

        auto it = kTimestampRe.globalMatch(line);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            const qint64 minutes = match.captured(1).toLongLong();
            const qint64 seconds = match.captured(2).toLongLong();
            qint64 millis = 0;
            const QString frac = match.captured(3);
            if (frac.size() == 1) {
                millis = frac.toLongLong() * 100;
            } else if (frac.size() == 2) {
                millis = frac.toLongLong() * 10;
            } else if (frac.size() == 3) {
                millis = frac.toLongLong();
            }

            timestamps.append((minutes * 60LL + seconds) * 1000LL + millis);
            lastMatchEnd = match.capturedEnd();
        }

        if (timestamps.isEmpty()) {
            continue;
        }

        const QString text = line.mid(lastMatchEnd).trimmed();
        for (qint64 ts : std::as_const(timestamps)) {
            result.append(LyricLine{ts, text});
        }
    }

    std::stable_sort(result.begin(), result.end(),
                     [](const LyricLine &a, const LyricLine &b) {
                         return a.timeMs < b.timeMs;
                     });

    return result;
}

QString LyricsController::cacheDirPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
        + QStringLiteral("/lyrics");
}

QString LyricsController::makeCacheKey(const QString &title,
                                       const QString &artist,
                                       const QString &album,
                                       int durationSec)
{
    const QString canonical = title.toLower()
        + QLatin1Char('\x1f')
        + artist.toLower()
        + QLatin1Char('\x1f')
        + album.toLower()
        + QLatin1Char('\x1f')
        + QString::number(durationSec);

    return QString::fromLatin1(
        QCryptographicHash::hash(canonical.toUtf8(), QCryptographicHash::Sha256).toHex());
}

QString LyricsController::cacheFilePath(const QString &key)
{
    return cacheDirPath() + QLatin1Char('/') + key + QStringLiteral(".json");
}

int LyricsController::normalizeCacheLimitMb(int limitMb)
{
    if (limitMb <= 0) {
        return 0;
    }
    if (limitMb <= 10) {
        return 10;
    }
    if (limitMb <= 25) {
        return 25;
    }
    return 100;
}

QString LyricsController::readFromCache(const QString &key)
{
    if (m_cacheLimitMb <= 0) {
        return QString();
    }

    const QString path = cacheFilePath(key);
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return QString();
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        QFile::remove(path);
        refreshCacheStats();
        return QString();
    }

    QJsonObject obj = doc.object();
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const qint64 cachedAtMs = obj.value(QStringLiteral("cachedAt")).toInteger(0);

    if (cachedAtMs <= 0 || (nowMs - cachedAtMs) > kCacheExpiryMs) {
        QFile::remove(path);
        refreshCacheStats();
        return QString();
    }

    const QString syncedLyrics = obj.value(QStringLiteral("syncedLyrics")).toString().trimmed();
    if (syncedLyrics.isEmpty()) {
        QFile::remove(path);
        refreshCacheStats();
        return QString();
    }

    // Touch lastAccess for LRU ordering.
    obj.insert(QStringLiteral("lastAccess"), nowMs);
    QSaveFile saveFile(path);
    if (saveFile.open(QIODevice::WriteOnly)) {
        saveFile.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        saveFile.commit();
    }

    return syncedLyrics;
}

void LyricsController::writeToCache(const QString &key, const QString &syncedLyrics)
{
    if (m_cacheLimitMb <= 0 || syncedLyrics.trimmed().isEmpty()) {
        return;
    }

    const QString dirPath = cacheDirPath();
    QDir dir(dirPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        return;
    }

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    QJsonObject obj;
    obj.insert(QStringLiteral("cachedAt"), nowMs);
    obj.insert(QStringLiteral("lastAccess"), nowMs);
    obj.insert(QStringLiteral("syncedLyrics"), syncedLyrics);

    QSaveFile file(cacheFilePath(key));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(obj).toJson(QJsonDocument::Compact));
        file.commit();
    }

    pruneCacheIfNeeded();
    refreshCacheStats();
}

void LyricsController::pruneCacheIfNeeded()
{
    if (m_cacheLimitMb <= 0) {
        return;
    }

    const QString dirPath = cacheDirPath();
    QDir dir(dirPath);
    if (!dir.exists()) {
        return;
    }

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    const qint64 limitBytes = static_cast<qint64>(m_cacheLimitMb) * 1024LL * 1024LL;

    QList<CacheEntryInfo> entries;
    qint64 totalBytes = 0;

    const QFileInfoList fileInfos = dir.entryInfoList(QStringList{QStringLiteral("*.json")}, QDir::Files);
    entries.reserve(fileInfos.size());

    for (const QFileInfo &info : fileInfos) {
        const QString path = info.absoluteFilePath();
        qint64 cachedAtMs = 0;
        qint64 lastAccessMs = info.lastModified().toMSecsSinceEpoch();

        QFile file(path);
        if (file.open(QIODevice::ReadOnly)) {
            const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
            file.close();
            if (doc.isObject()) {
                const QJsonObject obj = doc.object();
                cachedAtMs = obj.value(QStringLiteral("cachedAt")).toInteger(0);
                lastAccessMs = obj.value(QStringLiteral("lastAccess")).toInteger(lastAccessMs);
            }
        }

        if (cachedAtMs <= 0 || (nowMs - cachedAtMs) > kCacheExpiryMs) {
            QFile::remove(path);
            continue;
        }

        const qint64 size = info.size();
        entries.append(CacheEntryInfo{path, size, lastAccessMs, cachedAtMs});
        totalBytes += size;
    }

    if (totalBytes <= limitBytes) {
        return;
    }

    std::sort(entries.begin(), entries.end(),
              [](const CacheEntryInfo &a, const CacheEntryInfo &b) {
                  if (a.lastAccessMs != b.lastAccessMs) {
                      return a.lastAccessMs < b.lastAccessMs;
                  }
                  return a.cachedAtMs < b.cachedAtMs;
              });

    for (const CacheEntryInfo &entry : std::as_const(entries)) {
        if (totalBytes <= limitBytes) {
            break;
        }
        if (QFile::remove(entry.path)) {
            totalBytes -= entry.sizeBytes;
        }
    }
}
