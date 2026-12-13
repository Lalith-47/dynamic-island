#include "mpriscontroller.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusVariant>
#include <QTimer>
#include <QUrl>
#include <QVariantMap>

static const QString s_mprisPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
static const QString s_objectPath = QStringLiteral("/org/mpris/MediaPlayer2");
static const QString s_rootInterface = QStringLiteral("org.mpris.MediaPlayer2");
static const QString s_playerInterface = QStringLiteral("org.mpris.MediaPlayer2.Player");
static const QString s_propertiesInterface = QStringLiteral("org.freedesktop.DBus.Properties");

MprisController::MprisController(QObject *parent)
    : QObject(parent)
{
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QString(), s_objectPath, s_propertiesInterface,
                QStringLiteral("PropertiesChanged"), this,
                SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"), this,
                SLOT(onNameOwnerChanged(QString, QString, QString)));

    m_timer = new QTimer(this);
    m_timer->setInterval(500);
    connect(m_timer, &QTimer::timeout, this, &MprisController::pollPosition);

    refresh();
    m_timer->start();
}

MprisController::~MprisController() = default;

void MprisController::refresh()
{
    scanPlayers();
    readAll();
}

void MprisController::setService(const QString &service)
{
    if (m_service == service) {
        return;
    }
    m_service = service;
    m_serviceOwner = service.isEmpty()
        ? QString()
        : QDBusConnection::sessionBus().interface()->serviceOwner(service).value();
    if (m_service.isEmpty()) {
        clearMetadata();
    }
    Q_EMIT playerChanged();
}

bool MprisController::isIgnoredPlayer(const QString &service)
{
    if (m_ignoredCache.contains(service)) {
        return m_ignoredCache.value(service);
    }

    const QString suffix = service.mid(s_mprisPrefix.size()).toLower();
    static const QStringList s_imageViewers = {
        QStringLiteral("gwenview"),
        QStringLiteral("eog"),
        QStringLiteral("loupe"),
        QStringLiteral("nomacs"),
        QStringLiteral("ristretto"),
        QStringLiteral("feh"),
        QStringLiteral("imv"),
        QStringLiteral("qimgv"),
        QStringLiteral("viewnior"),
        QStringLiteral("shotwell"),
        QStringLiteral("showfoto"),
        QStringLiteral("digikam"),
        QStringLiteral("gthumb"),
        QStringLiteral("pix"),
    };
    for (const QString &viewer : s_imageViewers) {
        if (suffix == viewer || suffix.startsWith(viewer + QLatin1Char('.'))) {
            m_ignoredCache.insert(service, true);
            return true;
        }
    }

    QDBusInterface props(service, s_objectPath, s_propertiesInterface);
    const QDBusReply<QVariant> mimeReply =
        props.call(QStringLiteral("Get"), s_rootInterface, QStringLiteral("SupportedMimeTypes"));
    if (mimeReply.isValid()) {
        const QStringList mimes = unwrapValue(mimeReply.value()).toStringList();
        if (!mimes.isEmpty()) {
            bool hasImage = false;
            bool hasAudioOrVideo = false;
            for (const QString &mime : mimes) {
                if (mime.startsWith(QLatin1String("image/"))) {
                    hasImage = true;
                } else if (mime.startsWith(QLatin1String("audio/"))
                           || mime.startsWith(QLatin1String("video/"))
                           || mime.startsWith(QLatin1String("application/ogg"))
                           || mime.startsWith(QLatin1String("application/x-matroska"))) {
                    hasAudioOrVideo = true;
                    break;
                }
            }
            if (hasImage && !hasAudioOrVideo) {
                m_ignoredCache.insert(service, true);
                return true;
            }
        }
    }

    m_ignoredCache.insert(service, false);
    return false;
}

bool MprisController::isImageMetadata(const QVariantMap &metadata)
{
    const qint64 lengthUs = metadata.value(QStringLiteral("mpris:length")).toLongLong();
    if (lengthUs > 0) {
        return false;
    }

    const QString urlStr = metadata.value(QStringLiteral("xesam:url")).toString();
    const QString candidate = !urlStr.isEmpty()
        ? QUrl(urlStr).path().toLower()
        : metadata.value(QStringLiteral("xesam:title")).toString().toLower();
    if (candidate.isEmpty()) {
        return false;
    }

    static const QStringList s_imageExts = {
        QStringLiteral(".png"),  QStringLiteral(".jpg"),  QStringLiteral(".jpeg"),
        QStringLiteral(".webp"), QStringLiteral(".gif"),  QStringLiteral(".bmp"),
        QStringLiteral(".svg"),  QStringLiteral(".avif"), QStringLiteral(".heic"),
        QStringLiteral(".tiff"), QStringLiteral(".tif"),  QStringLiteral(".ico"),
        QStringLiteral(".jxl"),
    };
    for (const QString &ext : s_imageExts) {
        if (candidate.endsWith(ext)) {
            return true;
        }
    }
    return false;
}

QStringList MprisController::playerNames() const
{
    QDBusInterface dbus(QStringLiteral("org.freedesktop.DBus"),
                        QStringLiteral("/org/freedesktop/DBus"),
                        QStringLiteral("org.freedesktop.DBus"));
    const QDBusReply<QStringList> reply = dbus.call(QStringLiteral("ListNames"));
    QStringList names;
    for (const QString &name : reply.value()) {
        if (name.startsWith(s_mprisPrefix)) {
            names.append(name);
        }
    }
    return names;
}

void MprisController::scanPlayers()
{
    const QStringList names = playerNames();

    // Prefer a player that is actually playing, so a paused background app
    // does not hide the video that is currently being watched.
    QString playingService;
    QString firstService;
    for (const QString &name : names) {
        if (isIgnoredPlayer(name)) {
            continue;
        }
        QDBusInterface props(name, s_objectPath, s_propertiesInterface);
        const QDBusReply<QVariant> metaReply =
            props.call(QStringLiteral("Get"), s_playerInterface, QStringLiteral("Metadata"));
        if (metaReply.isValid()) {
            const QVariant unwrapped = unwrapValue(metaReply.value());
            if (unwrapped.canConvert<QVariantMap>() && isImageMetadata(unwrapped.toMap())) {
                continue;
            }
        }
        if (firstService.isEmpty()) {
            firstService = name;
        }
        const QDBusReply<QVariant> reply =
            props.call(QStringLiteral("Get"), s_playerInterface, QStringLiteral("PlaybackStatus"));
        if (reply.isValid()
            && unwrapValue(reply.value()).toString() == QLatin1String("Playing")) {
            playingService = name;
            break;
        }
    }

    const QString chosen = !playingService.isEmpty() ? playingService : firstService;
    if (chosen != m_service) {
        setService(chosen);
    }
}

void MprisController::readAll()
{
    if (m_service.isEmpty()) {
        return;
    }

    const QVariant metadata = getProperty(QStringLiteral("Metadata"));
    if (metadata.canConvert<QVariantMap>()) {
        applyMetadata(metadata.toMap());
    }

    const bool playing = getProperty(QStringLiteral("PlaybackStatus")).toString() == QLatin1String("Playing");
    if (playing != m_playing) {
        m_playing = playing;
        Q_EMIT playingChanged();
    }

    bool canSeekOk = false;
    const QVariant canSeekVal = getProperty(QStringLiteral("CanSeek"), &canSeekOk);
    const bool canSeek = canSeekOk ? canSeekVal.toBool() : (m_length > 0);
    if (canSeek != m_canSeek) {
        m_canSeek = canSeek;
        Q_EMIT metadataChanged();
    }

    if (!m_seekHoldTimer.isValid() || m_seekHoldTimer.elapsed() >= 700) {
        bool positionOk = false;
        const QVariant position = getProperty(QStringLiteral("Position"), &positionOk);
        if (positionOk) {
            const qint64 pos = position.toLongLong() / 1000;
            if (pos != m_position) {
                m_position = pos;
                Q_EMIT positionChanged();
            }
        }
    }
}

QVariant MprisController::unwrapValue(const QVariant &value)
{
    if (value.userType() == qMetaTypeId<QDBusVariant>()) {
        return unwrapValue(value.value<QDBusVariant>().variant());
    }
    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        const QDBusArgument argument = value.value<QDBusArgument>();
        switch (argument.currentType()) {
        case QDBusArgument::MapType: {
            QVariantMap map = qdbus_cast<QVariantMap>(argument);
            for (auto it = map.begin(); it != map.end(); ++it) {
                it.value() = unwrapValue(it.value());
            }
            return map;
        }
        case QDBusArgument::ArrayType: {
            QVariantList list = qdbus_cast<QVariantList>(argument);
            for (QVariant &item : list) {
                item = unwrapValue(item);
            }
            return list;
        }
        case QDBusArgument::VariantType:
            return unwrapValue(qdbus_cast<QVariant>(argument));
        default:
            break;
        }
    }
    return value;
}

QVariant MprisController::getProperty(const QString &name, bool *ok)
{
    if (m_service.isEmpty()) {
        if (ok) {
            *ok = false;
        }
        return {};
    }
    QDBusInterface props(m_service, s_objectPath, s_propertiesInterface);
    const QDBusReply<QVariant> reply = props.call(QStringLiteral("Get"), s_playerInterface, name);
    if (ok) {
        *ok = reply.isValid();
    }
    if (!reply.isValid()) {
        return {};
    }
    return unwrapValue(reply.value());
}

void MprisController::clearMetadata()
{
    bool changed = false;
    if (!m_title.isEmpty()) { m_title.clear(); changed = true; }
    if (!m_artist.isEmpty()) { m_artist.clear(); changed = true; }
    if (!m_artUrl.isEmpty()) { m_artUrl.clear(); changed = true; }
    if (m_length != 0) { m_length = 0; changed = true; }
    if (m_canSeek) { m_canSeek = false; changed = true; }
    m_trackId.clear();
    if (changed) {
        Q_EMIT metadataChanged();
    }
    if (m_position != 0) {
        m_position = 0;
        Q_EMIT positionChanged();
    }
    if (m_playing) {
        m_playing = false;
        Q_EMIT playingChanged();
    }
}

void MprisController::applyMetadata(const QVariantMap &metadata)
{
    if (isImageMetadata(metadata)) {
        clearMetadata();
        return;
    }

    const QString title = metadata.value(QStringLiteral("xesam:title")).toString();
    const QString artist = metadata.value(QStringLiteral("xesam:artist")).toStringList().join(QStringLiteral(", "));
    const QString artUrl = metadata.value(QStringLiteral("mpris:artUrl")).toString();
    const qint64 length = metadata.value(QStringLiteral("mpris:length")).toLongLong() / 1000;
    const QString trackId = metadata.value(QStringLiteral("mpris:trackid")).value<QDBusObjectPath>().path();

    bool changed = false;
    if (m_title != title) { m_title = title; changed = true; }
    if (m_artist != artist) { m_artist = artist; changed = true; }
    if (m_artUrl != artUrl) { m_artUrl = artUrl; changed = true; }
    if (m_length != length) { m_length = length; changed = true; }
    if (m_trackId != trackId) { m_trackId = trackId; }
    const bool nextCanSeek = length > 0;
    if (!m_canSeek && nextCanSeek) { m_canSeek = true; changed = true; }
    if (changed) {
        Q_EMIT metadataChanged();
    }
}

void MprisController::onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &)
{
    if (interface != s_playerInterface) {
        return;
    }

    const QString sender = calledFromDBus() ? message().service() : QString();
    const bool fromActivePlayer = !m_serviceOwner.isEmpty() && sender == m_serviceOwner;

    if (!fromActivePlayer) {
        if (changed.contains(QStringLiteral("PlaybackStatus"))
            && unwrapValue(changed.value(QStringLiteral("PlaybackStatus"))).toString() == QLatin1String("Playing")) {
            refresh();
        }
        return;
    }

    if (changed.contains(QStringLiteral("Metadata"))) {
        const QVariant metadata = unwrapValue(changed.value(QStringLiteral("Metadata")));
        if (metadata.canConvert<QVariantMap>()) {
            applyMetadata(metadata.toMap());
        }
    }
    if (changed.contains(QStringLiteral("PlaybackStatus"))) {
        const bool playing = unwrapValue(changed.value(QStringLiteral("PlaybackStatus"))).toString() == QLatin1String("Playing");
        if (playing != m_playing) {
            m_playing = playing;
            Q_EMIT playingChanged();
        }
    }
}

void MprisController::onNameOwnerChanged(const QString &name, const QString &, const QString &newOwner)
{
    if (!name.startsWith(s_mprisPrefix)) {
        return;
    }
    if (newOwner.isEmpty()) {
        m_ignoredCache.remove(name);
        if (m_service == name) {
            setService(QString());
        }
    }
    refresh();
}

void MprisController::pollPosition()
{
    bool ok = false;
    const QVariant position = getProperty(QStringLiteral("Position"), &ok);
    if (!ok) {
        // Player may have disappeared.
        refresh();
        return;
    }
    if (m_seekHoldTimer.isValid() && m_seekHoldTimer.elapsed() < 700) {
        return;
    }
    const qint64 pos = position.toLongLong() / 1000;
    if (pos != m_position) {
        m_position = pos;
        Q_EMIT positionChanged();
    }
}

void MprisController::call(const QString &method)
{
    if (m_service.isEmpty()) {
        return;
    }
    QDBusInterface player(m_service, s_objectPath, s_playerInterface);
    player.call(method);
}

void MprisController::playPause()
{
    call(QStringLiteral("PlayPause"));
    // Optimistically flip; the PropertiesChanged signal will confirm.
    m_playing = !m_playing;
    Q_EMIT playingChanged();
}

void MprisController::next()
{
    call(QStringLiteral("Next"));
}

void MprisController::previous()
{
    call(QStringLiteral("Previous"));
}

void MprisController::seekRelative(qint64 milliseconds)
{
    if (m_service.isEmpty()) {
        return;
    }
    QDBusMessage msg = QDBusMessage::createMethodCall(
        m_service, s_objectPath, s_playerInterface, QStringLiteral("Seek"));
    msg << qint64(milliseconds * 1000);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void MprisController::seekTo(qint64 milliseconds)
{
    if (m_service.isEmpty()) {
        return;
    }
    const qint64 target = m_length > 0
        ? qBound<qint64>(0, milliseconds, m_length)
        : qMax<qint64>(0, milliseconds);
    const qint64 deltaMs = target - m_position;

    if (target != m_position) {
        m_position = target;
        Q_EMIT positionChanged();
    }
    m_seekHoldTimer.restart();

    if (!m_trackId.isEmpty()) {
        QDBusMessage msg = QDBusMessage::createMethodCall(
            m_service, s_objectPath, s_playerInterface, QStringLiteral("SetPosition"));
        msg << QVariant::fromValue(QDBusObjectPath(m_trackId)) << qint64(target * 1000);
        QDBusPendingCall call = QDBusConnection::sessionBus().asyncCall(msg);
        auto *watcher = new QDBusPendingCallWatcher(call, this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, deltaMs](QDBusPendingCallWatcher *) {
            if (watcher->isError()) {
                seekRelative(deltaMs);
            }
            watcher->deleteLater();
        });
    } else {
        seekRelative(deltaMs);
    }
}

qreal MprisController::progress() const
{
    if (m_length <= 0) {
        return 0.0;
    }
    return qBound(0.0, qreal(m_position) / qreal(m_length), 1.0);
}

QString MprisController::formatTime(qint64 milliseconds)
{
    const qint64 total = qMax<qint64>(0, milliseconds / 1000);
    const qint64 hours = total / 3600;
    const int minutes = int((total % 3600) / 60);
    const int seconds = int(total % 60);
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2").arg(minutes).arg(seconds, 2, 10, QLatin1Char('0'));
}

QString MprisController::formattedPosition() const
{
    return formatTime(m_position);
}

QString MprisController::formattedLength() const
{
    return formatTime(m_length);
}
