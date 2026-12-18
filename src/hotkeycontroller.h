#pragma once

#include <QObject>
#include <QString>

class QAction;

/**
 * Registers global keyboard shortcuts via KF6::GlobalAccel so Dynamic Island
 * can be toggled or asked for a quick lookup from any window.
 */
class HotkeyController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString toggleShortcut READ toggleShortcut NOTIFY shortcutsChanged)
    Q_PROPERTY(QString lookupShortcut READ lookupShortcut NOTIFY shortcutsChanged)
    Q_PROPERTY(bool available READ available NOTIFY shortcutsChanged)

public:
    explicit HotkeyController(QObject *parent = nullptr);
    ~HotkeyController() override = default;

    QString toggleShortcut() const;
    QString lookupShortcut() const;
    bool available() const { return m_available; }

    Q_INVOKABLE void openShortcutSettings();

Q_SIGNALS:
    void toggleVisibleRequested();
    void quickLookupRequested();
    void shortcutsChanged();

private:
    QString formatShortcut(const QAction *action) const;

    QAction *m_toggleAction = nullptr;
    QAction *m_lookupAction = nullptr;
    bool m_available = false;
};
