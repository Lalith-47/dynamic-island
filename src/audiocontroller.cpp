#include "audiocontroller.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTimer>
#include <QVariantMap>

#include <algorithm>
#include <functional>
#include <memory>

namespace {

void runProcess(QObject *owner, const QString &program, const QStringList &arguments,
                std::function<void(int, const QString &)> callback)
{
    auto *process = new QProcess(owner);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    process->setProcessEnvironment(environment);
    auto done = std::make_shared<bool>(false);
    QObject::connect(process, &QProcess::finished, owner,
                     [process, callback, done](int exitCode, QProcess::ExitStatus status) {
                         if (*done) {
                             return;
                         }
                         *done = true;
                         const QString output = QString::fromUtf8(process->readAllStandardOutput());
                         process->deleteLater();
                         callback(status == QProcess::NormalExit ? exitCode : -1, output);
                     });
    QObject::connect(process, &QProcess::errorOccurred, owner,
                     [process, callback, done](QProcess::ProcessError) {
                         if (*done) {
                             return;
                         }
                         *done = true;
                         process->deleteLater();
                         callback(-1, QString());
                     });
    process->start(program, arguments);
}

int volumePercent(const QJsonObject &object)
{
    const QJsonObject volume = object.value(QStringLiteral("volume")).toObject();
    for (auto it = volume.constBegin(); it != volume.constEnd(); ++it) {
        const QJsonObject channel = it.value().toObject();
        const QString percent = channel.value(QStringLiteral("value_percent")).toString();
        if (!percent.isEmpty()) {
            return qBound(0, percent.left(percent.size() - 1).toInt(), 150);
        }
        const double raw = channel.value(QStringLiteral("value")).toDouble();
        if (raw > 0.0) {
            return qBound(0, qRound(raw * 100.0 / 65536.0), 150);
        }
    }
    return 0;
}

QVariantMap deviceEntry(const QJsonObject &object, bool isSource, const QString &defaultName)
{
    const QString name = object.value(QStringLiteral("name")).toString();
    const QJsonObject properties = object.value(QStringLiteral("properties")).toObject();

    QVariantMap entry;
    entry.insert(QStringLiteral("index"), object.value(QStringLiteral("index")).toInt());
    entry.insert(QStringLiteral("name"), name);
    entry.insert(QStringLiteral("description"),
                 object.value(QStringLiteral("description")).toString());
    entry.insert(QStringLiteral("volume"), volumePercent(object));
    entry.insert(QStringLiteral("muted"), object.value(QStringLiteral("mute")).toBool());
    entry.insert(QStringLiteral("isDefault"), !defaultName.isEmpty() && name == defaultName);

    QString icon = properties.value(QStringLiteral("device.icon_name")).toString();
    if (icon.isEmpty()) {
        icon = isSource ? QStringLiteral("audio-input-microphone-symbolic")
                        : QStringLiteral("audio-card-symbolic");
    }
    entry.insert(QStringLiteral("icon"), icon);
    return entry;
}

} // namespace

AudioController::AudioController(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(2500);
    connect(m_timer, &QTimer::timeout, this, &AudioController::poll);
    m_timer->start();

    poll();
}

void AudioController::setRaiseMaxVolume(bool enabled)
{
    if (m_raiseMaxVolume == enabled) {
        return;
    }
    m_raiseMaxVolume = enabled;
    Q_EMIT raiseMaxVolumeChanged();
}

void AudioController::poll()
{
    if (m_busy) {
        return;
    }
    m_busy = true;

    runProcess(this, QStringLiteral("pactl"),
               {QStringLiteral("-f"), QStringLiteral("json"), QStringLiteral("list")},
               [this](int exitCode, const QString &output) {
                   runProcess(this, QStringLiteral("pactl"),
                              {QStringLiteral("info")},
                              [this, exitCode, output](int infoExit, const QString &info) {
                                  m_busy = false;
                                  if (exitCode != 0) {
                                      return;
                                  }

                                  QJsonParseError parseError;
                                  const QJsonDocument document =
                                      QJsonDocument::fromJson(output.toUtf8(), &parseError);
                                  if (parseError.error != QJsonParseError::NoError
                                      || !document.isObject()) {
                                      return;
                                  }
                                  const QJsonObject root = document.object();

                                  QString defaultSink;
                                  QString defaultSource;
                                  if (infoExit == 0) {
                                      const QStringList lines = info.split(QLatin1Char('\n'));
                                      for (const QString &line : lines) {
                                          if (line.startsWith(QStringLiteral("Default Sink: "))) {
                                              defaultSink = line.mid(14).trimmed();
                                          } else if (line.startsWith(QStringLiteral("Default Source: "))) {
                                              defaultSource = line.mid(16).trimmed();
                                          }
                                      }
                                  }

                                  QVariantList sinks;
                                  const QJsonArray sinkArray =
                                      root.value(QStringLiteral("sinks")).toArray();
                                  for (const QJsonValue &value : sinkArray) {
                                      sinks.append(deviceEntry(value.toObject(), false, defaultSink));
                                  }

                                  QVariantList sources;
                                  const QJsonArray sourceArray =
                                      root.value(QStringLiteral("sources")).toArray();
                                  for (const QJsonValue &value : sourceArray) {
                                      const QJsonObject object = value.toObject();
                                      const QString name = object.value(QStringLiteral("name")).toString();
                                      if (name.endsWith(QStringLiteral(".monitor"))) {
                                          continue;
                                      }
                                      sources.append(deviceEntry(object, true, defaultSource));
                                  }

                                  QVariantList streams;
                                  const QJsonArray inputArray =
                                      root.value(QStringLiteral("sink_inputs")).toArray();
                                  for (const QJsonValue &value : inputArray) {
                                      const QJsonObject object = value.toObject();
                                      const QJsonObject properties =
                                          object.value(QStringLiteral("properties")).toObject();
                                      QString name = properties.value(QStringLiteral("application.name")).toString();
                                      if (name.isEmpty()) {
                                          name = properties.value(QStringLiteral("application.process.binary")).toString();
                                      }
                                      if (name.isEmpty()) {
                                          name = object.value(QStringLiteral("media_name")).toString();
                                      }
                                      if (name.isEmpty()) {
                                          name = QStringLiteral("Application");
                                      }
                                      QString icon = properties.value(QStringLiteral("application.icon_name")).toString();
                                      if (icon.isEmpty()) {
                                          icon = properties.value(QStringLiteral("application.process.binary")).toString();
                                      }
                                      if (icon.isEmpty()) {
                                          icon = QStringLiteral("audio-card-symbolic");
                                      }

                                      QVariantMap entry;
                                      entry.insert(QStringLiteral("index"),
                                                   object.value(QStringLiteral("index")).toInt());
                                      entry.insert(QStringLiteral("name"), name);
                                      entry.insert(QStringLiteral("icon"), icon);
                                      entry.insert(QStringLiteral("volume"), volumePercent(object));
                                      entry.insert(QStringLiteral("muted"),
                                                   object.value(QStringLiteral("mute")).toBool());
                                      entry.insert(QStringLiteral("sink"),
                                                   object.value(QStringLiteral("sink")).toInt());
                                      streams.append(entry);
                                  }

                                  if (sinks != m_sinks || sources != m_sources) {
                                      m_sinks = sinks;
                                      m_sources = sources;
                                      Q_EMIT devicesChanged();
                                  }
                                  if (streams != m_streams) {
                                      m_streams = streams;
                                      Q_EMIT streamsChanged();
                                  }
                              });
               });
}

void AudioController::applyCommand(const QStringList &arguments)
{
    QProcess::startDetached(QStringLiteral("pactl"), arguments);
    QTimer::singleShot(120, this, &AudioController::refresh);
}

void AudioController::refresh()
{
    poll();
}

void AudioController::setDefaultSink(const QString &name)
{
    if (!name.isEmpty()) {
        applyCommand({QStringLiteral("set-default-sink"), name});
    }
}

void AudioController::setDefaultSource(const QString &name)
{
    if (!name.isEmpty()) {
        applyCommand({QStringLiteral("set-default-source"), name});
    }
}

void AudioController::setSinkVolume(int index, int percent)
{
    const int maxVol = m_raiseMaxVolume ? 150 : 100;
    applyCommand({QStringLiteral("set-sink-volume"), QString::number(index),
                  QStringLiteral("%1%").arg(qBound(0, percent, maxVol))});
}

void AudioController::setSourceVolume(int index, int percent)
{
    const int maxVol = m_raiseMaxVolume ? 150 : 100;
    applyCommand({QStringLiteral("set-source-volume"), QString::number(index),
                  QStringLiteral("%1%").arg(qBound(0, percent, maxVol))});
}

void AudioController::setStreamVolume(int index, int percent)
{
    const int maxVol = m_raiseMaxVolume ? 150 : 100;
    applyCommand({QStringLiteral("set-sink-input-volume"), QString::number(index),
                  QStringLiteral("%1%").arg(qBound(0, percent, maxVol))});
}

void AudioController::toggleSinkMute(int index)
{
    applyCommand({QStringLiteral("set-sink-mute"), QString::number(index),
                  QStringLiteral("toggle")});
}

void AudioController::toggleSourceMute(int index)
{
    applyCommand({QStringLiteral("set-source-mute"), QString::number(index),
                  QStringLiteral("toggle")});
}

void AudioController::toggleStreamMute(int index)
{
    applyCommand({QStringLiteral("set-sink-input-mute"), QString::number(index),
                  QStringLiteral("toggle")});
}
