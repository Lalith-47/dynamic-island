#pragma once

#include <QByteArray>
#include <QString>

/**
 * Shared helper for writing, loading, running, unloading, and cleaning up
 * temporary KWin scripts securely in XDG_RUNTIME_DIR (0600 permissions).
 */
class KWinFocusHelper
{
public:
    /**
     * Strictly sanitizes a window-match key using the allowlist [A-Za-z0-9._:-].
     * Strips newlines, quotes, backslashes, Unicode line/paragraph separators,
     * and any other potentially dangerous characters.
     */
    static QString sanitizeKey(const QString &rawKey);

    /**
     * Returns XDG_RUNTIME_DIR (QStandardPaths::RuntimeLocation), falling back
     * to TempLocation only if the runtime directory is unavailable.
     */
    static QString secureRuntimeDir();

    /**
     * Writes jsContent to a QTemporaryFile (mode 0600) in secureRuntimeDir(),
     * unloads any previous script with scriptName, loads and runs the new one.
     *
     * If outTempFilePath is non-null, ownership of removing the file is given
     * to the caller (call unloadScript(scriptName, path) on teardown).
     * Otherwise the file is automatically removed after a short delay once KWin
     * has loaded and executed it.
     */
    static bool writeAndRunScript(const QString &scriptName,
                                  const QByteArray &jsContent,
                                  QString *outTempFilePath = nullptr);

    /**
     * Unloads the named KWin script and deletes tempFilePath if non-empty.
     */
    static void unloadScript(const QString &scriptName,
                             const QString &tempFilePath = QString());

    /**
     * Focuses the first KWin window whose desktopFileName, resourceClass
     * (or caption when matchCaption is true) contains the sanitized key.
     */
    static void focusWindowByKey(const QString &rawKey,
                                 const QString &scriptName,
                                 bool matchCaption = false);
};
