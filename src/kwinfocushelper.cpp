#include "kwinfocushelper.h"

#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLoggingCategory>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QTimer>

namespace {

constexpr int kTempCleanupDelayMs = 4000;

QString jsonEncodeString(const QString &value)
{
    const QJsonArray arr{value};
    const QByteArray json = QJsonDocument(arr).toJson(QJsonDocument::Compact);
    // Strip surrounding '[' and ']' from compact JSON array output.
    if (json.size() >= 2 && json.front() == '[' && json.back() == ']') {
        return QString::fromUtf8(json.mid(1, json.size() - 2));
    }
    return QStringLiteral("\"\"");
}

} // namespace

QString KWinFocusHelper::sanitizeKey(const QString &rawKey)
{
    static const QRegularExpression kDisallowed(QStringLiteral("[^A-Za-z0-9._:\\-]"));
    QString cleaned = rawKey.trimmed().toLower();
    // Explicitly remove JS line terminators (U+2028, U+2029) and any non-allowlisted chars.
    cleaned.remove(QChar(0x2028));
    cleaned.remove(QChar(0x2029));
    cleaned.remove(kDisallowed);
    // Bound key length defensively.
    if (cleaned.size() > 128) {
        cleaned.truncate(128);
    }
    return cleaned;
}

QString KWinFocusHelper::secureRuntimeDir()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (dir.isEmpty() || !QDir(dir).exists()) {
        dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    }
    return dir;
}

void KWinFocusHelper::unloadScript(const QString &scriptName, const QString &tempFilePath)
{
    if (!scriptName.isEmpty()) {
        QDBusInterface scripting(QStringLiteral("org.kde.KWin"),
                                 QStringLiteral("/Scripting"),
                                 QStringLiteral("org.kde.kwin.Scripting"));
        if (scripting.isValid()) {
            scripting.call(QStringLiteral("unloadScript"), scriptName);
        }
    }
    if (!tempFilePath.isEmpty()) {
        QFile::remove(tempFilePath);
    }
}

bool KWinFocusHelper::writeAndRunScript(const QString &scriptName,
                                        const QByteArray &jsContent,
                                        QString *outTempFilePath)
{
    const QString dir = secureRuntimeDir();
    if (dir.isEmpty()) {
        qWarning() << "KWinFocusHelper: no writable runtime directory available";
        return false;
    }

    QTemporaryFile file(dir + QStringLiteral("/dynamic-island-XXXXXX.js"));
    file.setAutoRemove(false);
    if (!file.open()) {
        qWarning() << "KWinFocusHelper: failed to create temporary KWin script in" << dir;
        return false;
    }

    const QString path = file.fileName();
    if (!file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
        qWarning() << "KWinFocusHelper: failed to set 0600 permissions on" << path;
    }

    const qint64 written = file.write(jsContent);
    file.close();
    if (written != jsContent.size()) {
        QFile::remove(path);
        return false;
    }

    QDBusInterface scripting(QStringLiteral("org.kde.KWin"),
                             QStringLiteral("/Scripting"),
                             QStringLiteral("org.kde.kwin.Scripting"));
    if (!scripting.isValid()) {
        QFile::remove(path);
        return false;
    }

    scripting.call(QStringLiteral("unloadScript"), scriptName);
    const QDBusReply<int> id = scripting.call(QStringLiteral("loadScript"), path, scriptName);
    if (!id.isValid() || id.value() < 0) {
        QFile::remove(path);
        return false;
    }

    QDBusInterface script(QStringLiteral("org.kde.KWin"),
                          QStringLiteral("/Scripting/Script%1").arg(id.value()),
                          QStringLiteral("org.kde.kwin.Script"));
    script.call(QStringLiteral("run"));

    if (outTempFilePath) {
        *outTempFilePath = path;
    } else {
        QTimer::singleShot(kTempCleanupDelayMs, [path]() {
            QFile::remove(path);
        });
    }
    return true;
}

void KWinFocusHelper::focusWindowByKey(const QString &rawKey,
                                       const QString &scriptName,
                                       bool matchCaption)
{
    const QString key = sanitizeKey(rawKey);
    if (key.isEmpty()) {
        return;
    }

    const QString encodedKey = jsonEncodeString(key);
    const QString condition = matchCaption
        ? QStringLiteral("df.indexOf(key) !== -1 || rc.indexOf(key) !== -1 || cap.indexOf(key) !== -1")
        : QStringLiteral("df.indexOf(key) !== -1 || rc.indexOf(key) !== -1");

    const QString js = QStringLiteral(
        "var key = %1;\n"
        "var list = workspace.windowList();\n"
        "for (var i = 0; i < list.length; i++) {\n"
        "  var w = list[i];\n"
        "  var df = (w.desktopFileName || '').toLowerCase();\n"
        "  var rc = (w.resourceClass || '').toLowerCase();\n"
        "  var cap = (w.caption || '').toLowerCase();\n"
        "  if (%2) {\n"
        "    if (w.minimized) w.minimized = false;\n"
        "    workspace.activeWindow = w;\n"
        "    break;\n"
        "  }\n"
        "}\n").arg(encodedKey, condition);

    writeAndRunScript(scriptName, js.toUtf8());
}
