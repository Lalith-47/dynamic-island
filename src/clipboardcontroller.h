#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

/**
 * Event-driven clipboard history controller for Dynamic Island.
 * Listens strictly to QClipboard::dataChanged() with zero polling.
 * Image thumbnails are scaled and stored in memory only (never written to disk).
 */
class ClipboardController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QString latestText READ latestText NOTIFY historyChanged)
    Q_PROPERTY(int count READ count NOTIFY historyChanged)

public:
    explicit ClipboardController(QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    QVariantList history() const;
    QString latestText() const;
    int count() const { return static_cast<int>(m_entries.size()); }

    Q_INVOKABLE void copyText(int index);
    Q_INVOKABLE void removeAt(int index);
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void enabledChanged();
    void historyChanged();

private slots:
    void onClipboardChanged();

private:
    struct ClipboardEntry {
        uint id = 0;
        QString type;         // "text" or "image"
        QString text;
        QString imageDataUrl; // "data:image/png;base64,..."
        QString timestamp;
    };

    void prependEntry(ClipboardEntry entry);

    bool m_enabled = true;
    uint m_nextId = 1;
    QList<ClipboardEntry> m_entries;
};
