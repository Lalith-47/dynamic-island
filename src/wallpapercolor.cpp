#include "wallpapercolor.h"

#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>

#include <QDBusInterface>
#include <QDBusReply>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QUrl>
#include <QVariantMap>

WallpaperColor::WallpaperColor(QObject *parent)
    : QObject(parent)
{
    auto config = KSharedConfig::openConfig(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));
    m_watcher = KConfigWatcher::create(config);
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this]() {
        refresh();
    });
    refresh();
}

WallpaperColor::~WallpaperColor() = default;

void WallpaperColor::walkGroups(const KSharedConfigPtr &config, const QString &groupName, QString &foundUrl) const
{
    if (foundUrl.isEmpty()) {
        const QString candidate = KConfigGroup(config, groupName).readEntry(QStringLiteral("Image"), QString());
        if (!candidate.isEmpty()) {
            foundUrl = candidate;
            return;
        }
    }
    const QStringList children = KConfigGroup(config, groupName).groupList();
    for (const QString &child : children) {
        walkGroups(config, groupName + QLatin1Char(']') + child + QLatin1Char('['), foundUrl);
        if (!foundUrl.isEmpty()) {
            return;
        }
    }
}

QString WallpaperColor::wallpaperUrl(const KSharedConfigPtr &config) const
{
    // Plasma 6: the active wallpaper plugin is stored on the desktop containment.
    for (const QString &top : config->groupList()) {
        if (!top.startsWith(QStringLiteral("Containments"))) {
            continue;
        }
        KConfigGroup containment(config, top);
        if (containment.readEntry(QStringLiteral("plugin"), QString()) != QLatin1String("org.kde.desktopcontainment")) {
            continue;
        }
        const QString plugin = containment.readEntry(QStringLiteral("wallpaperplugin"), QString());
        if (!plugin.isEmpty()) {
            const QString url = containment.group(QStringLiteral("Wallpaper"))
                                    .group(plugin)
                                    .group(QStringLiteral("General"))
                                    .readEntry(QStringLiteral("Image"), QString());
            if (!url.isEmpty()) {
                return url;
            }
        }
    }
    // Fallback: any Wallpaper/.../Image entry.
    QString url;
    for (const QString &top : config->groupList()) {
        if (top.startsWith(QStringLiteral("Containments"))) {
            walkGroups(config, top, url);
            if (!url.isEmpty()) {
                break;
            }
        }
    }
    return url;
}

void WallpaperColor::refresh()
{
    auto config = KSharedConfig::openConfig(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"));

    // Prefer Plasma's live wallpaper D-Bus API: it resolves the active screen.
    QString rawUrl;
    QDBusInterface shell(QStringLiteral("org.kde.plasmashell"),
                         QStringLiteral("/PlasmaShell"),
                         QStringLiteral("org.kde.PlasmaShell"));
    QDBusReply<QVariantMap> reply = shell.call(QStringLiteral("wallpaper"), 0u);
    if (reply.isValid()) {
        rawUrl = reply.value().value(QStringLiteral("Image")).toString();
    }
    if (rawUrl.isEmpty()) {
        rawUrl = wallpaperUrl(config);
    }
    const QString localPath = QUrl(rawUrl).isLocalFile() ? QUrl(rawUrl).toLocalFile() : rawUrl;

    if (localPath.isEmpty() || !QFileInfo::exists(localPath)) {
        return;
    }

    QImageReader reader(localPath);
    reader.setScaledSize(QSize(24, 24));
    const QImage image = reader.read();
    if (image.isNull()) {
        return;
    }

    quint64 r = 0, g = 0, b = 0, count = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() < 128) {
                continue;
            }
            const int hsvS = c.saturation();
            const int hsvV = c.value();
            if (hsvV < 30 || hsvV > 245 || hsvS < 20) {
                continue;
            }
            r += c.red();
            g += c.green();
            b += c.blue();
            ++count;
        }
    }

    QColor avg = count > 0 ? QColor(int(r / count), int(g / count), int(b / count)) : QColor(Qt::gray);
    QColor accent = avg;
    const int h = accent.hsvHue();
    const int s = qMax(accent.hsvSaturation(), 170);
    const int v = qBound(150, accent.value(), 220);
    accent = QColor::fromHsv(h, s, v);

    // Plasma already derives an accent from the wallpaper; use it when present.
    auto globals = KSharedConfig::openConfig(QStringLiteral("kdeglobals"), KConfig::NoGlobals);
    const QString accentValue = KConfigGroup(globals, QStringLiteral("General"))
                                    .readEntry(QStringLiteral("AccentColor"), QString());
    const QStringList parts = accentValue.split(QLatin1Char(','));
    if (parts.size() == 3) {
        bool okR = false, okG = false, okB = false;
        const int ar = parts.at(0).trimmed().toInt(&okR);
        const int ag = parts.at(1).trimmed().toInt(&okG);
        const int ab = parts.at(2).trimmed().toInt(&okB);
        if (okR && okG && okB) {
            accent = QColor(ar, ag, ab);
        }
    }

    if (m_path != localPath || m_color != avg || m_accent != accent) {
        m_path = localPath;
        m_color = avg;
        m_accent = accent;
        Q_EMIT colorChanged();
    }
}
