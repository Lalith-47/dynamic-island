#include "mpriscontroller.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <QTimer>
#include <QVariantMap>

static const QString s_mprisPrefix = QStringLiteral("org.mpris.MediaPlayer2.");
static const QString s_objectPath = QStringLiteral("/org/mpris/MediaPlayer2");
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
    Q_EMIT playerChanged();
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
        if (firstService.isEmpty()) {
            firstService = name;
        }
        QDBusInterface props(name, s_objectPath, s_propertiesInterface);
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

void MprisController::applyMetadata(const QVariantMap &metadata)
{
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
    if (changed) {
        Q_EMIT metadataChanged();
    }
}

void MprisController::onPropertiesChanged(const QString &interface, const QVariantMap &changed, const QStringList &)
{
    if (interface != s_playerInterface) {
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
        // A new player may have become active.
        if (playing) {
            refresh();
        }
    }
}

void MprisController::onNameOwnerChanged(const QString &name, const QString &, const QString &newOwner)
{
    if (!name.startsWith(s_mprisPrefix)) {
        return;
    }
    if (newOwner.isEmpty() && m_service == name) {
        setService(QString());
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
    QDBusInterface player(m_service, s_objectPath, s_playerInterface);
    player.call(QStringLiteral("Seek"), milliseconds * 1000);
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
    const int minutes = int(total / 60);
    const int seconds = int(total % 60);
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
