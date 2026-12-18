#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusError>
#include <QDBusMessage>
#include <QDateTime>
#include <QTextStream>

#include <limits>

namespace {
const QString kServiceName = QStringLiteral("org.kde.DynamicIsland");
const QString kObjectPath = QStringLiteral("/Activities");
const QString kInterfaceName = QStringLiteral("org.kde.DynamicIsland.Activities");

void printError(const QString &message)
{
    QTextStream err(stderr);
    err << message << '\n';
}

int sendCall(const QString &method, const QList<QVariant> &args)
{
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        printError(QStringLiteral("Error: could not connect to the D-Bus session bus."));
        return 1;
    }

    QDBusMessage msg = QDBusMessage::createMethodCall(
        kServiceName, kObjectPath, kInterfaceName, method);
    msg.setArguments(args);

    const QDBusMessage reply = bus.call(msg, QDBus::Block, 3000);
    if (reply.type() == QDBusMessage::ErrorMessage) {
        const QString errName = reply.errorName();
        if (errName == QLatin1String("org.freedesktop.DBus.Error.ServiceUnknown")
            || errName == QLatin1String("org.freedesktop.DBus.Error.NameHasNoOwner")) {
            printError(QStringLiteral(
                "Error: dynamic-island is not running on the session bus (%1).").arg(kServiceName));
        } else {
            printError(QStringLiteral("Error: %1: %2").arg(errName, reply.errorMessage()));
        }
        return 1;
    }

    return 0;
}

bool parseProgressOption(const QString &raw, double *out)
{
    bool ok = false;
    const double val = raw.toDouble(&ok);
    if (!ok) {
        return false;
    }
    *out = val;
    return true;
}
} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("dynamic-island-cli"));
    app.setApplicationVersion(QStringLiteral("0.2.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("CLI client for Dynamic Island Live Activities"));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption idOpt(
        QStringLiteral("id"), QStringLiteral("Activity identifier ([A-Za-z0-9._:-])."),
        QStringLiteral("id"));
    const QCommandLineOption titleOpt(
        QStringLiteral("title"), QStringLiteral("Activity title (max 120 chars)."),
        QStringLiteral("title"));
    const QCommandLineOption progressOpt(
        QStringLiteral("progress"), QStringLiteral("Progress 0.0..1.0, or < 0 for indeterminate."),
        QStringLiteral("value"));
    const QCommandLineOption iconOpt(
        QStringLiteral("icon"), QStringLiteral("Freedesktop icon name."),
        QStringLiteral("name"));

    parser.addPositionalArgument(
        QStringLiteral("command"),
        QStringLiteral("Subcommand: push, update, dismiss, clear"));

    parser.addOption(idOpt);
    parser.addOption(titleOpt);
    parser.addOption(progressOpt);
    parser.addOption(iconOpt);

    parser.process(app);

    const QStringList positional = parser.positionalArguments();
    if (positional.isEmpty()) {
        printError(QStringLiteral("Error: missing subcommand (push, update, dismiss, clear)."));
        parser.showHelp(1);
    }

    const QString command = positional.first();

    if (command == QLatin1String("push")) {
        if (!parser.isSet(titleOpt)) {
            printError(QStringLiteral("Error: 'push' requires --title."));
            return 1;
        }
        const QString title = parser.value(titleOpt);
        const QString id = parser.isSet(idOpt)
            ? parser.value(idOpt)
            : QStringLiteral("cli-%1").arg(QDateTime::currentMSecsSinceEpoch());
        const QString icon = parser.value(iconOpt);

        double progress = -1.0;
        if (parser.isSet(progressOpt) && !parseProgressOption(parser.value(progressOpt), &progress)) {
            printError(QStringLiteral("Error: invalid --progress value '%1'.").arg(parser.value(progressOpt)));
            return 1;
        }

        return sendCall(QStringLiteral("push"), {id, title, progress, icon});
    }

    if (command == QLatin1String("update")) {
        if (!parser.isSet(idOpt)) {
            printError(QStringLiteral("Error: 'update' requires --id."));
            return 1;
        }
        const QString id = parser.value(idOpt);
        const QString title = parser.value(titleOpt);

        double progress = std::numeric_limits<double>::quiet_NaN();
        if (parser.isSet(progressOpt) && !parseProgressOption(parser.value(progressOpt), &progress)) {
            printError(QStringLiteral("Error: invalid --progress value '%1'.").arg(parser.value(progressOpt)));
            return 1;
        }

        return sendCall(QStringLiteral("update"), {id, title, progress});
    }

    if (command == QLatin1String("dismiss")) {
        if (!parser.isSet(idOpt)) {
            printError(QStringLiteral("Error: 'dismiss' requires --id."));
            return 1;
        }
        return sendCall(QStringLiteral("dismiss"), {parser.value(idOpt)});
    }

    if (command == QLatin1String("clear")) {
        return sendCall(QStringLiteral("clear"), {});
    }

    printError(QStringLiteral("Error: unknown subcommand '%1' (expected push, update, dismiss, clear).").arg(command));
    return 1;
}
