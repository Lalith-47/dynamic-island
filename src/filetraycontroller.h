#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

/**
 * Reference-only file shelf controller.
 *
 * Stores file paths only (never copies or moves files). Optionally persists
 * the path list to ~/.config/dynamicislandrc under group [FileTray].
 */
class FileTrayController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(int count READ count NOTIFY itemsChanged)
    Q_PROPERTY(bool persist READ persist WRITE setPersist NOTIFY persistChanged)

public:
    explicit FileTrayController(QObject *parent = nullptr);

    QVariantList items() const;
    int count() const { return static_cast<int>(m_paths.size()); }

    bool persist() const { return m_persist; }
    void setPersist(bool persist);

    Q_INVOKABLE void addUrls(const QList<QUrl> &urls);
    Q_INVOKABLE void addPaths(const QStringList &paths);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clear();
    Q_INVOKABLE bool openAt(int index);
    Q_INVOKABLE QString mimeUrlsAt(int index) const;

Q_SIGNALS:
    void itemsChanged();
    void persistChanged();

private:
    void loadPaths();
    void savePaths() const;
    static QString normalizePath(const QString &path);

    QStringList m_paths;
    bool m_persist = true;
};
