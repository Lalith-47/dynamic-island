#pragma once

#include <KConfigWatcher>
#include <KSharedConfig>

#include <QColor>
#include <QObject>
#include <QString>

/**
 * Resolves the island accent color from the current Plasma wallpaper.
 * Reads the wallpaper URL from plasma-org.kde.plasma.desktop-appletsrc,
 * loads the image at a tiny size and derives an average + accent color.
 */
class WallpaperColor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QColor color READ color NOTIFY colorChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY colorChanged)
    Q_PROPERTY(QString wallpaperPath READ wallpaperPath NOTIFY colorChanged)

public:
    explicit WallpaperColor(QObject *parent = nullptr);
    ~WallpaperColor() override;

    QColor color() const { return m_color; }
    QColor accent() const { return m_accent; }
    QString wallpaperPath() const { return m_path; }

    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void colorChanged();

private:
    void walkGroups(const KSharedConfigPtr &config, const QString &groupName, QString &foundUrl) const;
    QString wallpaperUrl(const KSharedConfigPtr &config) const;

    QColor m_color;
    QColor m_accent;
    QString m_path;
    KConfigWatcher::Ptr m_watcher;
};
