#include "clipboardcontroller.h"

#include <QBuffer>
#include <QClipboard>
#include <QGuiApplication>
#include <QImage>
#include <QMimeData>
#include <QTime>
#include <QVariantMap>

namespace {
constexpr int kMaxHistory = 20;
constexpr int kMaxThumbWidth = 160;
constexpr int kMaxThumbHeight = 120;

QString imageToDataUrl(const QImage &image)
{
    if (image.isNull()) {
        return {};
    }

    QImage scaled = image;
    if (scaled.width() > kMaxThumbWidth || scaled.height() > kMaxThumbHeight) {
        scaled = scaled.scaled(kMaxThumbWidth, kMaxThumbHeight,
                               Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly)) {
        return {};
    }
    if (!scaled.save(&buffer, "PNG")) {
        return {};
    }

    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
}
} // namespace

ClipboardController::ClipboardController(QObject *parent)
    : QObject(parent)
{
    if (auto *clipboard = QGuiApplication::clipboard()) {
        connect(clipboard, &QClipboard::dataChanged,
                this, &ClipboardController::onClipboardChanged);
    }
}

void ClipboardController::setEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    emit enabledChanged();
}

QVariantList ClipboardController::history() const
{
    QVariantList result;
    result.reserve(m_entries.size());
    for (const auto &entry : m_entries) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), entry.id);
        map.insert(QStringLiteral("type"), entry.type);
        map.insert(QStringLiteral("text"), entry.text);
        map.insert(QStringLiteral("imageDataUrl"), entry.imageDataUrl);
        map.insert(QStringLiteral("timestamp"), entry.timestamp);
        result.append(map);
    }
    return result;
}

QString ClipboardController::latestText() const
{
    for (const auto &entry : m_entries) {
        if (entry.type == QLatin1String("text")) {
            return entry.text;
        }
    }
    return {};
}

void ClipboardController::copyText(int index)
{
    if (index < 0 || index >= m_entries.size()) {
        return;
    }
    const ClipboardEntry &entry = m_entries.at(index);
    if (entry.type != QLatin1String("text")) {
        return;
    }
    if (auto *clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(entry.text);
    }
}

void ClipboardController::removeAt(int index)
{
    if (index < 0 || index >= m_entries.size()) {
        return;
    }
    m_entries.removeAt(index);
    emit historyChanged();
}

void ClipboardController::clear()
{
    if (m_entries.isEmpty()) {
        return;
    }
    m_entries.clear();
    emit historyChanged();
}

void ClipboardController::onClipboardChanged()
{
    if (!m_enabled) {
        return;
    }

    auto *clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        return;
    }

    const QMimeData *mime = clipboard->mimeData();
    if (!mime) {
        return;
    }

    if (mime->hasImage()) {
        const QImage img = clipboard->image();
        const QString dataUrl = imageToDataUrl(img);
        if (!dataUrl.isEmpty()) {
            if (!m_entries.isEmpty()
                && m_entries.first().type == QLatin1String("image")
                && m_entries.first().imageDataUrl == dataUrl) {
                return;
            }
            ClipboardEntry entry;
            entry.id = m_nextId++;
            entry.type = QStringLiteral("image");
            entry.imageDataUrl = dataUrl;
            entry.timestamp = QTime::currentTime().toString(QStringLiteral("HH:mm"));
            prependEntry(std::move(entry));
            return;
        }
    }

    if (mime->hasText()) {
        const QString text = clipboard->text();
        if (text.isEmpty()) {
            return;
        }
        if (!m_entries.isEmpty()
            && m_entries.first().type == QLatin1String("text")
            && m_entries.first().text == text) {
            return;
        }
        ClipboardEntry entry;
        entry.id = m_nextId++;
        entry.type = QStringLiteral("text");
        entry.text = text;
        entry.timestamp = QTime::currentTime().toString(QStringLiteral("HH:mm"));
        prependEntry(std::move(entry));
    }
}

void ClipboardController::prependEntry(ClipboardEntry entry)
{
    m_entries.prepend(std::move(entry));
    while (m_entries.size() > kMaxHistory) {
        m_entries.removeLast();
    }
    emit historyChanged();
}
