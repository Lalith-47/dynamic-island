#include "filetraycontroller.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QVariantMap>

namespace {
constexpr auto kConfigFile = "dynamicislandrc";
constexpr auto kConfigGroup = "FileTray";
constexpr auto kPathsKey = "Paths";
} // namespace

FileTrayController::FileTrayController(QObject *parent)
    : QObject(parent)
{
    if (m_persist) {
        loadPaths();
    }
}

QVariantList FileTrayController::items() const
{
    QVariantList list;
    list.reserve(m_paths.size());

    for (const QString &path : m_paths) {
        const QFileInfo fi(path);
        QVariantMap entry;
        entry.insert(QStringLiteral("path"), path);
        entry.insert(QStringLiteral("url"), QUrl::fromLocalFile(path).toString());
        entry.insert(QStringLiteral("name"), fi.fileName().isEmpty() ? path : fi.fileName());
        entry.insert(QStringLiteral("sizeBytes"), (fi.exists() && !fi.isDir()) ? fi.size() : qint64(0));
        entry.insert(QStringLiteral("exists"), fi.exists());
        entry.insert(QStringLiteral("isDir"), fi.isDir());
        list.append(entry);
    }

    return list;
}

void FileTrayController::setPersist(bool persist)
{
    if (m_persist == persist) {
        return;
    }
    m_persist = persist;
    if (m_persist) {
        savePaths();
    }
    Q_EMIT persistChanged();
}

void FileTrayController::addUrls(const QList<QUrl> &urls)
{
    QStringList paths;
    paths.reserve(urls.size());
    for (const QUrl &url : urls) {
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
        } else if (url.scheme().isEmpty() && !url.toString().isEmpty()) {
            paths.append(url.toString());
        }
    }
    addPaths(paths);
}

void FileTrayController::addPaths(const QStringList &paths)
{
    bool changed = false;
    for (const QString &raw : paths) {
        const QString normalized = normalizePath(raw);
        if (normalized.isEmpty() || m_paths.contains(normalized)) {
            continue;
        }
        m_paths.append(normalized);
        changed = true;
    }
    if (changed) {
        if (m_persist) {
            savePaths();
        }
        Q_EMIT itemsChanged();
    }
}

void FileTrayController::removeAt(int index)
{
    if (index < 0 || index >= m_paths.size()) {
        return;
    }
    m_paths.removeAt(index);
    if (m_persist) {
        savePaths();
    }
    Q_EMIT itemsChanged();
}

void FileTrayController::clear()
{
    if (m_paths.isEmpty()) {
        return;
    }
    m_paths.clear();
    if (m_persist) {
        savePaths();
    }
    Q_EMIT itemsChanged();
}

bool FileTrayController::openAt(int index)
{
    if (index < 0 || index >= m_paths.size()) {
        return false;
    }
    return QDesktopServices::openUrl(QUrl::fromLocalFile(m_paths.at(index)));
}

QString FileTrayController::mimeUrlsAt(int index) const
{
    if (index < 0 || index >= m_paths.size()) {
        return QString();
    }
    return QUrl::fromLocalFile(m_paths.at(index)).toString();
}

void FileTrayController::loadPaths()
{
    auto config = KSharedConfig::openConfig(QLatin1String(kConfigFile));
    const KConfigGroup group = config->group(QLatin1String(kConfigGroup));
    const QStringList stored = group.readEntry(kPathsKey, QStringList());

    m_paths.clear();
    for (const QString &raw : stored) {
        const QString normalized = normalizePath(raw);
        if (!normalized.isEmpty() && !m_paths.contains(normalized)) {
            m_paths.append(normalized);
        }
    }
}

void FileTrayController::savePaths() const
{
    auto config = KSharedConfig::openConfig(QLatin1String(kConfigFile));
    KConfigGroup group = config->group(QLatin1String(kConfigGroup));
    group.writeEntry(kPathsKey, m_paths);
    group.syncNow();
}

QString FileTrayController::normalizePath(const QString &path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty()) {
        return QString();
    }
    return QDir::cleanPath(trimmed);
}
