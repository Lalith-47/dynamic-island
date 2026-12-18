#pragma once

#include <QColor>
#include <QDBusContext>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

class QTimer;

/**
 * MPRIS2 controller for whatever media source is active on the session bus:
 * browsers (YouTube, etc.), Spotify, VLC, Elisa, mpv — anything exposing
 * org.mpris.MediaPlayer2. Supports multi-player switching, smooth position
 * interpolation, album-art accent extraction, and window focusing.
 */
class MprisController : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_PROPERTY(QString title READ title NOTIFY metadataChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY metadataChanged)
    Q_PROPERTY(QString artUrl READ artUrl NOTIFY metadataChanged)
    Q_PROPERTY(QColor artAccent READ artAccent NOTIFY artAccentChanged)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 length READ length NOTIFY metadataChanged)
    Q_PROPERTY(qreal progress READ progress NOTIFY positionChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(bool hasPlayer READ hasPlayer NOTIFY playerChanged)
    Q_PROPERTY(bool canSeek READ canSeek NOTIFY metadataChanged)
    Q_PROPERTY(QString formattedPosition READ formattedPosition NOTIFY positionChanged)
    Q_PROPERTY(QString formattedLength READ formattedLength NOTIFY metadataChanged)
    Q_PROPERTY(QVariantList players READ players NOTIFY playersChanged)
    Q_PROPERTY(QString activeService READ activeService NOTIFY playerChanged)
    Q_PROPERTY(QString activePlayerName READ activePlayerName NOTIFY playerChanged)

public:
    explicit MprisController(QObject *parent = nullptr);
    ~MprisController() override;

    QString title() const { return m_title; }
    QString artist() const { return m_artist; }
    QString artUrl() const { return m_artUrl; }
    QColor artAccent() const { return m_artAccent; }
    qint64 position() const { return m_position; }
    qint64 length() const { return m_length; }
    qreal progress() const;
    bool playing() const { return m_playing; }
    bool hasPlayer() const { return !m_service.isEmpty(); }
    bool canSeek() const { return m_canSeek; }
    QString formattedPosition() const;
    QString formattedLength() const;
    QVariantList players() const { return m_players; }
    QString activeService() const { return m_service; }
    QString activePlayerName() const { return m_activePlayerName; }

    Q_INVOKABLE QString formatDuration(qint64 milliseconds) const { return formatTime(milliseconds); }
    Q_INVOKABLE void selectPlayer(const QString &service);
    Q_INVOKABLE void cyclePlayer();
    Q_INVOKABLE void focusActivePlayer();

public slots:
    void playPause();
    void next();
    void previous();
    void seekRelative(qint64 milliseconds);
    void seekTo(qint64 milliseconds);
    void refresh();

Q_SIGNALS:
    void metadataChanged();
    void artAccentChanged();
    void positionChanged();
    void playingChanged();
    void playerChanged();
    void playersChanged();

private slots:
    void onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);
    void onNameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);
    void pollPosition();
    void tickInterpolation();

private:
    void scanPlayers();
    void readAll();
    void applyMetadata(const QVariantMap &metadata);
    void clearMetadata();
    void updateArtAccent(const QString &artUrl);
    void updateInterpolationTimer();
    void syncBasePosition(qint64 posMs);
    void call(const QString &method);
    void setService(const QString &service);
    bool isIgnoredPlayer(const QString &service);
    QString playerIdentity(const QString &service);
    static bool isImageMetadata(const QVariantMap &metadata);
    QStringList playerNames() const;
    QVariant getProperty(const QString &name, bool *ok = nullptr);
    QVariant getRootProperty(const QString &service, const QString &name) const;
    static QVariant unwrapValue(const QVariant &value);
    static QString formatTime(qint64 milliseconds);
    static QString sanitizeArtUrl(const QString &rawUrl);

    QString m_service;
    QString m_serviceOwner;
    QString m_preferredService;
    QString m_activePlayerName;
    QVariantList m_players;
    QHash<QString, bool> m_ignoredCache;
    QHash<QString, QString> m_identityCache;
    QString m_title;
    QString m_artist;
    QString m_artUrl;
    QColor m_artAccent;
    QString m_trackId;
    qint64 m_position = 0;      // milliseconds
    qint64 m_basePosition = 0;  // milliseconds at last poll/seek
    qint64 m_length = 0;        // milliseconds
    qreal m_rate = 1.0;
    bool m_playing = false;
    bool m_canSeek = false;
    bool m_hasCanSeek = false;
    QElapsedTimer m_seekHoldTimer;
    QElapsedTimer m_interpClock;
    QTimer *m_timer = nullptr;
    QTimer *m_interpTimer = nullptr;
};
