#pragma once

#include <QHash>
#include <QObject>
#include <QRect>
#include <QRegion>
#include <QScreen>
#include <QString>
#include <QVariantList>

class QQuickWindow;

/**
 * Resolves the *primary* display as configured in System Settings
 * (KScreen priority 1) and exposes it to QML.
 *
 * Note: QGuiApplication::primaryScreen() is not reliable for this —
 * on this machine it reports eDP-1 while KScreen's primary output
 * (priority 1) is HDMI-A-1. We therefore ask kscreen-doctor which
 * output has priority 1 and match it against the Qt screens.
 *
 * When a QQuickWindow is attached, its LayerShellQt surface is pinned
 * to the same screen, so the overlay lands on the primary display.
 */
class IslandScreen : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QScreen *primaryScreen READ primaryScreen NOTIFY primaryScreenChanged)
    Q_PROPERTY(bool windowsSuspended READ windowsSuspended NOTIFY windowsSuspendedChanged)
    Q_PROPERTY(QRect geometry READ geometry NOTIFY geometryChanged)
    Q_PROPERTY(QRect availableGeometry READ availableGeometry NOTIFY geometryChanged)

public:
    explicit IslandScreen(QObject *parent = nullptr);

    QScreen *primaryScreen() const { return m_primary; }
    bool windowsSuspended() const { return m_windowsSuspended; }
    QRect geometry() const;
    QRect availableGeometry() const;

    /** Attach a QML window whose layer-shell surface should follow this screen. */
    Q_INVOKABLE void attachWindow(QQuickWindow *window);

    /**
     * Restrict pointer/touch input on @p window to the given rectangle so
     * transparent padding around the morphing notch passes clicks through.
     */
    Q_INVOKABLE void setInputMask(QQuickWindow *window, int x, int y, int width, int height);

    /** Enable or disable KWin Wayland compositor blur behind @p window, clipped to a rounded rect. */
    Q_INVOKABLE void setBlurEnabled(QQuickWindow *window, bool enabled);
    Q_INVOKABLE void setBlurRegion(QQuickWindow *window, bool enabled,
                                   int x, int y, int width, int height, int radius);
    /** Apply compositor blur and input mask over the union of rounded rects {x,y,width,height,radius}. */
    Q_INVOKABLE void setMultiBlurRegion(QQuickWindow *window, bool enabled,
                                        const QVariantList &rects);

public slots:
    void refresh();

Q_SIGNALS:
    void primaryScreenChanged();
    void windowsSuspendedChanged();
    void geometryChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setPrimary(QScreen *screen);
    void applyToWindows();
    void scheduleScreenChange();
    QString kscreenPrimaryName() const;

    QScreen *m_primary = nullptr;
    bool m_windowsSuspended = false;
    QList<QQuickWindow *> m_windows;
    QHash<QQuickWindow *, QRegion> m_masks;
};
