#include "mpriscontroller.h"

#include <QByteArray>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDateTime>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <QStandardPaths>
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

    m_interpTimer = new QTimer(this);
    m_interpTimer->setInterval(50);
    connect(m_interpTimer, &QTimer::timeout, this, &MprisController::tickInterpolation);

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
    m_activePlayerName = service.isEmpty() ? QString() : playerIdentity(service);
    if (m_service.isEmpty()) {
        clearMetadata();
    }
    Q_EMIT playerChanged();
}

QVariant MprisController::getRootProperty(const QString &service, const QString &name) const
{
    QDBusInterface props(service, s_objectPath, s_propertiesInterface);
    const QDBusReply<QVariant> reply = props.call(QStringLiteral("Get"), s_rootInterface, name);
    if (!reply.isValid()) {
        return {};
    }
    return unwrapValue(reply.value());
}

QString MprisController::playerIdentity(const QString &service)
{
    if (m_identityCache.contains(service)) {
        return m_identityCache.value(service);
    }
    QString id = getRootProperty(service, QStringLiteral("Identity")).toString().trimmed();
    if (id.isEmpty()) {
        id = service.mid(s_mprisPrefix.size()).section(QLatin1Char('.'), 0, 0);
        if (!id.isEmpty()) {
            id[0] = id[0].toUpper();
        }
    }
    m_identityCache.insert(service, id);
    return id;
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

    const QVariant mimeVal = getRootProperty(service, QStringLiteral("SupportedMimeTypes"));
    if (mimeVal.isValid()) {
        const QStringList mimes = mimeVal.toStringList();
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

    QVariantList nextPlayers;
    QString playingService;
    QString firstService;
    bool preferredAlive = false;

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
        const bool isPlaying = reply.isValid()
            && unwrapValue(reply.value()).toString() == QLatin1String("Playing");
        if (isPlaying && playingService.isEmpty()) {
            playingService = name;
        }
        if (name == m_preferredService) {
            preferredAlive = true;
        }

        QVariantMap entry;
        entry.insert(QStringLiteral("service"), name);
        entry.insert(QStringLiteral("identity"), playerIdentity(name));
        entry.insert(QStringLiteral("playing"), isPlaying);
        nextPlayers.append(entry);
    }

    if (m_players != nextPlayers) {
        m_players = nextPlayers;
        Q_EMIT playersChanged();
    }

    if (!preferredAlive) {
        m_preferredService.clear();
    }

    QString chosen;
    if (!m_preferredService.isEmpty()) {
        chosen = m_preferredService;
    } else if (!playingService.isEmpty()) {
        chosen = playingService;
    } else {
        chosen = firstService;
    }

    if (chosen != m_service) {
        setService(chosen);
    }
}

void MprisController::selectPlayer(const QString &service)
{
    if (service.isEmpty() || service == m_service) {
        return;
    }
    m_preferredService = service;
    setService(service);
    readAll();
}

void MprisController::cyclePlayer()
{
    if (m_players.size() < 2) {
        return;
    }
    int idx = -1;
    for (int i = 0; i < m_players.size(); ++i) {
        if (m_players.at(i).toMap().value(QStringLiteral("service")).toString() == m_service) {
            idx = i;
            break;
        }
    }
    const int nextIdx = (idx + 1) % m_players.size();
    selectPlayer(m_players.at(nextIdx).toMap().value(QStringLiteral("service")).toString());
}

void MprisController::focusActivePlayer()
{
    if (m_service.isEmpty()) {
        return;
    }
    QString key = getRootProperty(m_service, QStringLiteral("DesktopEntry")).toString().trimmed().toLower();
    if (key.isEmpty()) {
        key = m_service.mid(s_mprisPrefix.size()).section(QLatin1Char('.'), 0, 0).toLower();
    }
    if (key.isEmpty()) {
        return;
    }
    key.remove(QLatin1Char('"')).remove(QLatin1Char('\\'));

    const QString path = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/dynamic-island-focus.js");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    const QString js = QStringLiteral(
        "var key = \"%1\";"
        "var list = workspace.windowList();"
        "for (var i = 0; i < list.length; i++) {"
        "  var w = list[i];"
        "  var df = (w.desktopFileName || '').toLowerCase();"
        "  var rc = (w.resourceClass || '').toLowerCase();"
        "  if (df.indexOf(key) !== -1 || rc.indexOf(key) !== -1) {"
        "    if (w.minimized) w.minimized = false;"
        "    workspace.activeWindow = w;"
        "    break;"
        "  }"
        "}\n").arg(key);
    file.write(js.toUtf8());
    file.close();

    QDBusInterface scripting(QStringLiteral("org.kde.KWin"),
                             QStringLiteral("/Scripting"),
                             QStringLiteral("org.kde.kwin.Scripting"));
    const QDBusReply<int> id = scripting.call(QStringLiteral("loadScript"), path,
        QStringLiteral("dynamic-island-focus-%1").arg(QDateTime::currentMSecsSinceEpoch()));
    if (!id.isValid()) {
        return;
    }
    QDBusInterface script(QStringLiteral("org.kde.KWin"),
                          QStringLiteral("/Scripting/Script%1").arg(id.value()),
                          QStringLiteral("org.kde.kwin.Script"));
    script.call(QStringLiteral("run"));
}

void MprisController::syncBasePosition(qint64 posMs)
{
    m_basePosition = posMs;
    m_interpClock.restart();
    if (posMs != m_position) {
        m_position = posMs;
        Q_EMIT positionChanged();
    }
}

void MprisController::updateInterpolationTimer()
{
    if (m_playing && m_length > 0 && !m_service.isEmpty()) {
        if (!m_interpClock.isValid()) {
            m_interpClock.start();
        }
        if (!m_interpTimer->isActive()) {
            m_interpTimer->start();
        }
    } else if (m_interpTimer->isActive()) {
        m_interpTimer->stop();
    }
}

void MprisController::tickInterpolation()
{
    if (!m_playing || m_length <= 0) {
        m_interpTimer->stop();
        return;
    }
    if (m_seekHoldTimer.isValid() && m_seekHoldTimer.elapsed() < 700) {
        return;
    }
    const qint64 elapsed = qRound64(m_interpClock.elapsed() * m_rate);
    const qint64 est = qBound<qint64>(0, m_basePosition + elapsed, m_length);
    if (est != m_position) {
        m_position = est;
        Q_EMIT positionChanged();
    }
}

void MprisController::readAll()
{
    if (m_service.isEmpty()) {
        updateInterpolationTimer();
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

    bool rateOk = false;
    const QVariant rateVal = getProperty(QStringLiteral("Rate"), &rateOk);
    if (rateOk) {
        const qreal r = rateVal.toReal();
        if (r > 0.05 && r <= 4.0) {
            m_rate = r;
        }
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
            syncBasePosition(position.toLongLong() / 1000);
        }
    }

    updateInterpolationTimer();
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
    if (m_artAccent.isValid()) {
        m_artAccent = QColor();
        Q_EMIT artAccentChanged();
    }
    syncBasePosition(0);
    if (m_playing) {
        m_playing = false;
        Q_EMIT playingChanged();
    }
    updateInterpolationTimer();
}

void MprisController::updateArtAccent(const QString &artUrl)
{
    if (artUrl.isEmpty()) {
        if (m_artAccent.isValid()) {
            m_artAccent = QColor();
            Q_EMIT artAccentChanged();
        }
        return;
    }

    QImage image;
    if (artUrl.startsWith(QLatin1String("data:image/"))) {
        const int comma = artUrl.indexOf(QLatin1Char(','));
        if (comma > 0 && artUrl.left(comma).contains(QLatin1String("base64"))) {
            const QByteArray raw = QByteArray::fromBase64(artUrl.mid(comma + 1).toLatin1());
            image.loadFromData(raw);
            if (!image.isNull()) {
                image = image.scaled(24, 24, Qt::IgnoreAspectRatio, Qt::FastTransformation);
            }
        }
    } else {
        const QUrl url(artUrl);
        const QString localPath = url.isLocalFile() ? url.toLocalFile() : artUrl;
        if (QFile::exists(localPath)) {
            QImageReader reader(localPath);
            reader.setScaledSize(QSize(24, 24));
            image = reader.read();
        }
    }

    if (image.isNull()) {
        return;
    }

    quint64 r = 0, g = 0, b = 0, weightSum = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() < 128 || c.value() < 35 || c.saturation() < 25) {
                continue;
            }
            const quint64 w = quint64(c.saturation());
            r += quint64(c.red()) * w;
            g += quint64(c.green()) * w;
            b += quint64(c.blue()) * w;
            weightSum += w;
        }
    }

    QColor accent;
    if (weightSum > 0) {
        QColor avg(int(r / weightSum), int(g / weightSum), int(b / weightSum));
        accent = QColor::fromHsv(avg.hsvHue(), qMax(avg.hsvSaturation(), 155), qBound(150, avg.value(), 230));
    }

    if (accent != m_artAccent) {
        m_artAccent = accent;
        Q_EMIT artAccentChanged();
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
    bool artChanged = false;
    if (m_title != title) { m_title = title; changed = true; }
    if (m_artist != artist) { m_artist = artist; changed = true; }
    if (m_artUrl != artUrl) { m_artUrl = artUrl; changed = true; artChanged = true; }
    if (m_length != length) { m_length = length; changed = true; }
    if (m_trackId != trackId) { m_trackId = trackId; }
    const bool nextCanSeek = length > 0;
    if (!m_canSeek && nextCanSeek) { m_canSeek = true; changed = true; }
    if (changed) {
        Q_EMIT metadataChanged();
    }
    if (artChanged) {
        updateArtAccent(m_artUrl);
    }
    updateInterpolationTimer();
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
            m_preferredService.clear();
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
            updateInterpolationTimer();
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
        m_identityCache.remove(name);
        if (m_preferredService == name) {
            m_preferredService.clear();
        }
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
        refresh();
        return;
    }
    if (m_seekHoldTimer.isValid() && m_seekHoldTimer.elapsed() < 700) {
        return;
    }
    syncBasePosition(position.toLongLong() / 1000);
}

void MprisController::call(const QString &method)
{
    if (m_service.isEmpty()) {
        return;
    }
    QDBusMessage msg = QDBusMessage::createMethodCall(
        m_service, s_objectPath, s_playerInterface, method);
    QDBusConnection::sessionBus().asyncCall(msg);
}

void MprisController::playPause()
{
    call(QStringLiteral("PlayPause"));
    m_playing = !m_playing;
    Q_EMIT playingChanged();
    updateInterpolationTimer();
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

    syncBasePosition(target);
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
