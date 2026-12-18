#include "liveactivitycontroller.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDBusVirtualObject>
#include <QDateTime>
#include <QRegularExpression>
#include <QVariantMap>

#include <cmath>

namespace {
const QString kServiceName = QStringLiteral("org.kde.DynamicIsland");
const QString kObjectPath = QStringLiteral("/Activities");
const QString kInterfaceName = QStringLiteral("org.kde.DynamicIsland.Activities");

constexpr int kMaxActivities = 10;
constexpr int kMaxIdLength = 64;
constexpr int kMaxTitleLength = 120;
constexpr int kMaxIconLength = 120;
} // namespace

class LiveActivityBusHook : public QDBusVirtualObject
{
public:
    explicit LiveActivityBusHook(LiveActivityController *owner)
        : QDBusVirtualObject(owner)
        , m_owner(owner)
    {
    }

    QString introspect(const QString &) const override
    {
        return QStringLiteral(
            "<interface name=\"org.kde.DynamicIsland.Activities\">\n"
            "  <method name=\"push\">\n"
            "    <arg direction=\"in\" type=\"s\" name=\"id\"/>\n"
            "    <arg direction=\"in\" type=\"s\" name=\"title\"/>\n"
            "    <arg direction=\"in\" type=\"d\" name=\"progress\"/>\n"
            "    <arg direction=\"in\" type=\"s\" name=\"icon\"/>\n"
            "  </method>\n"
            "  <method name=\"update\">\n"
            "    <arg direction=\"in\" type=\"s\" name=\"id\"/>\n"
            "    <arg direction=\"in\" type=\"s\" name=\"title\"/>\n"
            "    <arg direction=\"in\" type=\"d\" name=\"progress\"/>\n"
            "  </method>\n"
            "  <method name=\"dismiss\">\n"
            "    <arg direction=\"in\" type=\"s\" name=\"id\"/>\n"
            "  </method>\n"
            "  <method name=\"clear\"/>\n"
            "</interface>\n");
    }

    bool handleMessage(const QDBusMessage &message, const QDBusConnection &connection) override
    {
        if (message.type() != QDBusMessage::MethodCallMessage
            || message.interface() != kInterfaceName) {
            return false;
        }

        const QString member = message.member();
        const QList<QVariant> args = message.arguments();

        if (member == QLatin1String("push")) {
            if (args.size() != 4) {
                connection.send(message.createErrorReply(
                    QDBusError::InvalidArgs,
                    QStringLiteral("push expects (id: string, title: string, progress: double, icon: string)")));
                return true;
            }
            const bool ok = m_owner->push(
                args.at(0).toString(),
                args.at(1).toString(),
                args.at(2).toDouble(),
                args.at(3).toString());
            if (!ok) {
                connection.send(message.createErrorReply(
                    QDBusError::InvalidArgs,
                    QStringLiteral("Invalid activity id; allowed characters: [A-Za-z0-9._:-]")));
                return true;
            }
            connection.send(message.createReply());
            return true;
        }

        if (member == QLatin1String("update")) {
            if (args.size() != 3) {
                connection.send(message.createErrorReply(
                    QDBusError::InvalidArgs,
                    QStringLiteral("update expects (id: string, title: string, progress: double)")));
                return true;
            }
            const bool ok = m_owner->update(
                args.at(0).toString(),
                args.at(1).toString(),
                args.at(2).toDouble());
            if (!ok) {
                connection.send(message.createErrorReply(
                    QDBusError::InvalidArgs,
                    QStringLiteral("Activity id not found or invalid")));
                return true;
            }
            connection.send(message.createReply());
            return true;
        }

        if (member == QLatin1String("dismiss")) {
            if (args.size() != 1) {
                connection.send(message.createErrorReply(
                    QDBusError::InvalidArgs,
                    QStringLiteral("dismiss expects (id: string)")));
                return true;
            }
            m_owner->dismiss(args.at(0).toString());
            connection.send(message.createReply());
            return true;
        }

        if (member == QLatin1String("clear")) {
            if (!args.isEmpty()) {
                connection.send(message.createErrorReply(
                    QDBusError::InvalidArgs,
                    QStringLiteral("clear expects no arguments")));
                return true;
            }
            m_owner->clear();
            connection.send(message.createReply());
            return true;
        }

        connection.send(message.createErrorReply(
            QDBusError::UnknownMethod,
            QStringLiteral("Unknown method: %1").arg(member)));
        return true;
    }

private:
    LiveActivityController *m_owner = nullptr;
};

LiveActivityController::LiveActivityController(QObject *parent)
    : QObject(parent)
{
    registerDBusObject();
}

LiveActivityController::~LiveActivityController()
{
    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && m_busHook) {
        bus.unregisterObject(kObjectPath);
    }
}

void LiveActivityController::registerDBusObject()
{
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        return;
    }

    bus.registerService(kServiceName);
    m_busHook = std::make_unique<LiveActivityBusHook>(this);
    bus.registerVirtualObject(kObjectPath, m_busHook.get(), QDBusConnection::SingleNode);
}

QVariantList LiveActivityController::activities() const
{
    QVariantList result;
    result.reserve(m_entries.size());
    for (const auto &entry : m_entries) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), entry.id);
        map.insert(QStringLiteral("title"), entry.title);
        map.insert(QStringLiteral("progress"), entry.progress);
        map.insert(QStringLiteral("icon"), entry.icon);
        map.insert(QStringLiteral("updatedMs"), entry.updatedMs);
        result.append(map);
    }
    return result;
}

bool LiveActivityController::push(const QString &id,
                                  const QString &title,
                                  double progress,
                                  const QString &icon)
{
    if (!isValidId(id)) {
        return false;
    }

    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const QString cleanTitle = truncateString(title, kMaxTitleLength);
    const QString cleanIcon = truncateString(icon, kMaxIconLength);
    const double cleanProgress = normalizeProgress(progress);

    const int existingIndex = indexOfId(id);
    if (existingIndex >= 0) {
        ActivityEntry entry = m_entries.takeAt(existingIndex);
        entry.title = cleanTitle;
        entry.progress = cleanProgress;
        entry.icon = cleanIcon;
        entry.updatedMs = now;
        m_entries.prepend(std::move(entry));
    } else {
        ActivityEntry entry;
        entry.id = id;
        entry.title = cleanTitle;
        entry.progress = cleanProgress;
        entry.icon = cleanIcon;
        entry.updatedMs = now;
        m_entries.prepend(std::move(entry));
        while (m_entries.size() > kMaxActivities) {
            m_entries.removeLast();
        }
    }

    emit activitiesChanged();
    return true;
}

bool LiveActivityController::update(const QString &id,
                                    const QString &title,
                                    double progress)
{
    if (!isValidId(id)) {
        return false;
    }

    const int idx = indexOfId(id);
    if (idx < 0) {
        return false;
    }

    ActivityEntry entry = m_entries.takeAt(idx);
    if (!title.isEmpty()) {
        entry.title = truncateString(title, kMaxTitleLength);
    }
    if (!std::isnan(progress)) {
        entry.progress = normalizeProgress(progress);
    }
    entry.updatedMs = QDateTime::currentMSecsSinceEpoch();
    m_entries.prepend(std::move(entry));

    emit activitiesChanged();
    return true;
}

bool LiveActivityController::dismiss(const QString &id)
{
    if (!isValidId(id)) {
        return false;
    }

    const int idx = indexOfId(id);
    if (idx < 0) {
        return false;
    }

    m_entries.removeAt(idx);
    emit activitiesChanged();
    return true;
}

void LiveActivityController::clear()
{
    if (m_entries.isEmpty()) {
        return;
    }
    m_entries.clear();
    emit activitiesChanged();
}

int LiveActivityController::indexOfId(const QString &id) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

bool LiveActivityController::isValidId(const QString &id)
{
    if (id.isEmpty() || id.size() > kMaxIdLength) {
        return false;
    }
    static const QRegularExpression kAllowlist(QStringLiteral("^[A-Za-z0-9._:-]+$"));
    return kAllowlist.match(id).hasMatch();
}

QString LiveActivityController::truncateString(const QString &value, int maxLen)
{
    if (value.size() <= maxLen) {
        return value;
    }
    return value.left(maxLen);
}

double LiveActivityController::normalizeProgress(double progress)
{
    if (std::isnan(progress) || progress < 0.0) {
        return -1.0;
    }
    if (progress > 1.0) {
        return 1.0;
    }
    return progress;
}
