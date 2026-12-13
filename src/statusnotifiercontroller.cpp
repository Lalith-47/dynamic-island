#include "statusnotifiercontroller.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QBuffer>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QImage>
#include <QList>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>

namespace {
const QString kWatcherService = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kWatcherPath = QStringLiteral("/StatusNotifierWatcher");
const QString kWatcherInterface = QStringLiteral("org.kde.StatusNotifierWatcher");
const QString kItemInterface = QStringLiteral("org.kde.StatusNotifierItem");
const QString kAyatanaItemInterface = QStringLiteral("org.ayatana.StatusNotifierItem");

struct StatusPixmap
{
    int width = 0;
    int height = 0;
    QByteArray data;
};

} // namespace

Q_DECLARE_METATYPE(StatusPixmap)
Q_DECLARE_METATYPE(QList<StatusPixmap>)

namespace {

const QDBusArgument &operator>>(const QDBusArgument &argument, StatusPixmap &pixmap)
{
    argument.beginStructure();
    argument >> pixmap.width >> pixmap.height >> pixmap.data;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator<<(QDBusArgument &argument, const StatusPixmap &pixmap)
{
    argument.beginStructure();
    argument << pixmap.width << pixmap.height << pixmap.data;
    argument.endStructure();
    return argument;
}

QVariant unwrapVariant(const QVariant &value)
{
    if (value.userType() == qMetaTypeId<QDBusVariant>()) {
        return value.value<QDBusVariant>().variant();
    }
    return value;
}

QString pixmapDataUrl(const QString &service, const QString &path, const QString &interface)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    message << interface << QStringLiteral("IconPixmap");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return {};
    }
    const QVariant argument = unwrapVariant(reply.arguments().at(0));
    if (argument.userType() != qMetaTypeId<QDBusArgument>()) {
        return {};
    }

    QDBusArgument dbusArgument = argument.value<QDBusArgument>();
    const QList<StatusPixmap> pixmaps = qdbus_cast<QList<StatusPixmap>>(dbusArgument);
    const StatusPixmap *best = nullptr;
    for (const StatusPixmap &pixmap : pixmaps) {
        if (pixmap.width <= 0 || pixmap.height <= 0
            || pixmap.data.size() < pixmap.width * pixmap.height * 4) {
            continue;
        }
        if (!best || pixmap.width * pixmap.height > best->width * best->height) {
            best = &pixmap;
        }
    }
    if (!best) {
        return {};
    }

    QImage image(reinterpret_cast<const uchar *>(best->data.constData()),
                 best->width, best->height, best->width * 4, QImage::Format_ARGB32);
    image = image.rgbSwapped();

    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
}

QVariantMap itemProperties(const QString &service, const QString &path,
                           const QString &interface)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        service, path, QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("GetAll"));
    message << interface;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return {};
    }
    const QVariant argument = unwrapVariant(reply.arguments().at(0));
    if (argument.userType() != qMetaTypeId<QDBusArgument>()) {
        return {};
    }
    QDBusArgument dbusArgument = argument.value<QDBusArgument>();
    return qdbus_cast<QVariantMap>(dbusArgument);
}

} // namespace

StatusNotifierController::StatusNotifierController(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<StatusPixmap>();
    qDBusRegisterMetaType<QList<StatusPixmap>>();

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setSingleShot(true);
    m_refreshTimer->setInterval(350);
    connect(m_refreshTimer, &QTimer::timeout, this, &StatusNotifierController::loadItems);

    m_timer = new QTimer(this);
    m_timer->setInterval(15000);
    connect(m_timer, &QTimer::timeout, this, &StatusNotifierController::loadItems);
    m_timer->start();

    QDBusConnection::sessionBus().connect(
        kWatcherService, kWatcherPath, kWatcherInterface,
        QStringLiteral("StatusNotifierItemRegistered"), this, SLOT(scheduleRefresh()));
    QDBusConnection::sessionBus().connect(
        kWatcherService, kWatcherPath, kWatcherInterface,
        QStringLiteral("StatusNotifierItemUnregistered"), this, SLOT(scheduleRefresh()));

    loadItems();
}

void StatusNotifierController::scheduleRefresh()
{
    if (!m_refreshTimer->isActive()) {
        m_refreshTimer->start();
    }
}

void StatusNotifierController::loadItems()
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        kWatcherService, kWatcherPath,
        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    message << kWatcherInterface << QStringLiteral("RegisteredStatusNotifierItems");
    const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 800);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return;
    }

    const QVariant argument = unwrapVariant(reply.arguments().at(0));
    if (argument.userType() != qMetaTypeId<QStringList>()) {
        return;
    }
    const QStringList registered = argument.toStringList();

    QVariantList items;
    for (const QString &entry : registered) {
        const int slash = entry.indexOf(QLatin1Char('/'));
        if (slash <= 0) {
            continue;
        }
        const QString service = entry.left(slash);
        const QString path = entry.mid(slash);

        QVariantMap properties = itemProperties(service, path, kItemInterface);
        if (properties.isEmpty()) {
            properties = itemProperties(service, path, kAyatanaItemInterface);
        }
        if (properties.isEmpty()) {
            continue;
        }

        QString title = properties.value(QStringLiteral("Title")).toString().trimmed();
        const QString id = properties.value(QStringLiteral("Id")).toString().trimmed();
        if (title.isEmpty()) {
            title = id;
        }
        if (title.isEmpty()) {
            continue;
        }
        QString icon = properties.value(QStringLiteral("IconName")).toString().trimmed();

        QString iconData;
        if (properties.value(QStringLiteral("IconName")).toString().trimmed().isEmpty()) {
            iconData = pixmapDataUrl(service, path, kItemInterface);
            if (iconData.isEmpty()) {
                iconData = pixmapDataUrl(service, path, kAyatanaItemInterface);
            }
        }
        if (icon.isEmpty()) {
            icon = QStringLiteral("application-x-executable");
        }

        QVariantMap item;
        item.insert(QStringLiteral("service"), service);
        item.insert(QStringLiteral("path"), path);
        item.insert(QStringLiteral("title"), title);
        item.insert(QStringLiteral("icon"), icon);
        item.insert(QStringLiteral("iconData"), iconData);
        items.append(item);
    }

    if (items != m_items) {
        m_items = items;
        Q_EMIT itemsChanged();
    }
}

void StatusNotifierController::activate(int index)
{
    if (index < 0 || index >= m_items.size()) {
        return;
    }
    const QVariantMap item = m_items.at(index).toMap();
    const QString service = item.value(QStringLiteral("service")).toString();
    const QString path = item.value(QStringLiteral("path")).toString();

    QDBusMessage message = QDBusMessage::createMethodCall(
        service, path, kItemInterface, QStringLiteral("Activate"));
    message << int(0) << int(0);
    QDBusConnection::sessionBus().send(message);
}

void StatusNotifierController::refresh()
{
    loadItems();
}

void StatusNotifierController::openNotificationSettings()
{
    QProcess::startDetached(QStringLiteral("kcmshell6"), {QStringLiteral("kcm_notifications")});
}
