#pragma once

#include <KConfigWatcher>

#include <QColor>
#include <QObject>
#include <QString>

/**
 * Small read-only configuration object backed by ~/.config/dynamicislandrc.
 *
 *   [General]
 *   colorMode=0        # 0 = Plasma color scheme, 1 = wallpaper, 2 = custom
 *   customColor=#111115
 *   customAccent=#ff6b45
 *   opacity=96
 */
class IslandConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int colorMode READ colorMode CONSTANT)
    Q_PROPERTY(QColor customColor READ customColor CONSTANT)
    Q_PROPERTY(QColor customAccent READ customAccent CONSTANT)
    Q_PROPERTY(qreal opacity READ opacity CONSTANT)
    Q_PROPERTY(bool reserveSpace READ reserveSpace CONSTANT)
    Q_PROPERTY(int topGap READ topGap WRITE setTopGap NOTIFY topGapChanged)
    Q_PROPERTY(bool hasTopPanel READ hasTopPanel NOTIFY hasTopPanelChanged)
    Q_PROPERTY(bool alignTopPanel READ alignTopPanel WRITE setAlignTopPanel NOTIFY alignTopPanelChanged)

public:
    explicit IslandConfig(QObject *parent = nullptr);

    int colorMode() const { return m_colorMode; }
    QColor customColor() const { return m_customColor; }
    QColor customAccent() const { return m_customAccent; }
    qreal opacity() const { return m_opacity; }
    bool reserveSpace() const { return m_reserveSpace; }
    int topGap() const { return m_topGap; }
    bool hasTopPanel() const { return m_hasTopPanel; }
    bool alignTopPanel() const { return m_alignTopPanel; }

    void setTopGap(int gap);
    void setAlignTopPanel(bool align);

Q_SIGNALS:
    void topGapChanged();
    void hasTopPanelChanged();
    void alignTopPanelChanged();

private:
    void refreshTopPanel();

    int m_colorMode = 0;
    QColor m_customColor = QStringLiteral("#111115");
    QColor m_customAccent = QStringLiteral("#ff6b45");
    qreal m_opacity = 0.96;
    bool m_reserveSpace = true;
    int m_topGap = 26;
    bool m_hasTopPanel = false;
    bool m_alignTopPanel = true;
    bool m_hasCustomTopGap = false;
    KConfigWatcher::Ptr m_plasmaWatcher;

    void syncTopPanels(bool align);
};
