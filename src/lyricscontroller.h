#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

class QNetworkAccessManager;
class QNetworkReply;

/**
 * Opt-in synced lyrics controller backed by lrclib.net with an optional
 * bounded LRU disk cache. Disabled by default; makes zero network requests
 * while enabled is false.
 */
class LyricsController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(QVariantList lines READ lines NOTIFY linesChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentLineChanged)
    Q_PROPERTY(QString currentLine READ currentLine NOTIFY currentLineChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool found READ found NOTIFY foundChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(int syncOffsetMs READ syncOffsetMs WRITE setSyncOffsetMs NOTIFY syncOffsetMsChanged)
    Q_PROPERTY(int btSyncOffsetMs READ btSyncOffsetMs WRITE setBtSyncOffsetMs NOTIFY btSyncOffsetMsChanged)
    Q_PROPERTY(bool bluetoothOutput READ bluetoothOutput WRITE setBluetoothOutput NOTIFY bluetoothOutputChanged)
    Q_PROPERTY(int cacheLimitMb READ cacheLimitMb WRITE setCacheLimitMb NOTIFY cacheLimitMbChanged)
    Q_PROPERTY(qint64 cacheBytes READ cacheBytes NOTIFY cacheStatsChanged)
    Q_PROPERTY(int cacheCount READ cacheCount NOTIFY cacheStatsChanged)

public:
    explicit LyricsController(QObject *parent = nullptr);
    ~LyricsController() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    QVariantList lines() const { return m_lines; }
    int currentIndex() const { return m_currentIndex; }
    QString currentLine() const { return m_currentLine; }
    bool loading() const { return m_loading; }
    bool found() const { return m_found; }
    QString error() const { return m_error; }

    int syncOffsetMs() const { return m_syncOffsetMs; }
    void setSyncOffsetMs(int offsetMs);

    int btSyncOffsetMs() const { return m_btSyncOffsetMs; }
    void setBtSyncOffsetMs(int offsetMs);

    bool bluetoothOutput() const { return m_bluetoothOutput; }
    void setBluetoothOutput(bool bluetooth);

    int cacheLimitMb() const { return m_cacheLimitMb; }
    void setCacheLimitMb(int limitMb);

    qint64 cacheBytes() const { return m_cacheBytes; }
    int cacheCount() const { return m_cacheCount; }

    Q_INVOKABLE void fetch(const QString &title,
                           const QString &artist,
                           const QString &album = QString(),
                           double durationSec = 0.0);
    Q_INVOKABLE void updatePosition(qint64 positionMs);
    Q_INVOKABLE void clear();
    Q_INVOKABLE void clearCache();
    Q_INVOKABLE void refreshCacheStats();

Q_SIGNALS:
    void enabledChanged();
    void linesChanged();
    void currentLineChanged();
    void loadingChanged();
    void foundChanged();
    void errorChanged();
    void syncOffsetMsChanged();
    void btSyncOffsetMsChanged();
    void bluetoothOutputChanged();
    void cacheLimitMbChanged();
    void cacheStatsChanged();

private:
    struct LyricLine {
        qint64 timeMs = 0;
        QString text;
    };

    void abortActiveReply();
    void setLoading(bool loading);
    void setFound(bool found);
    void setError(const QString &error);
    void applySyncedLyrics(const QString &lrcText);
    void clearLyricsData();

    static QList<LyricLine> parseLrc(const QString &lrcText);
    static QString cacheDirPath();
    static QString makeCacheKey(const QString &title,
                                const QString &artist,
                                const QString &album,
                                int durationSec);
    static QString cacheFilePath(const QString &key);
    static int normalizeCacheLimitMb(int limitMb);

    QString readFromCache(const QString &key);
    void writeToCache(const QString &key, const QString &syncedLyrics);
    void pruneCacheIfNeeded();

    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_activeReply = nullptr;
    quint64 m_requestGeneration = 0;

    bool m_enabled = false;
    QList<LyricLine> m_parsedLines;
    QVariantList m_lines;
    int m_currentIndex = -1;
    QString m_currentLine;
    qint64 m_lastPositionMs = 0;

    bool m_loading = false;
    bool m_found = false;
    QString m_error;

    int m_syncOffsetMs = 0;
    int m_btSyncOffsetMs = 0;
    bool m_bluetoothOutput = false;

    int m_cacheLimitMb = 25;
    qint64 m_cacheBytes = 0;
    int m_cacheCount = 0;
};
