#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

/**
 * Runtime compatibility and dependency check for Dynamic Island.
 * Logs Qt, KDE/Plasma/KWin environment, session type, D-Bus service
 * availability, and presence of helper CLI tools on PATH.
 */
class CompatCheck : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList missingDependencies READ missingDependencies CONSTANT)
    Q_PROPERTY(bool hasPipeWire READ hasPipeWire CONSTANT)
    Q_PROPERTY(bool hasTlp READ hasTlp CONSTANT)
    Q_PROPERTY(bool hasPowerProfilesDaemon READ hasPowerProfilesDaemon CONSTANT)
    Q_PROPERTY(QString sessionType READ sessionType CONSTANT)
    Q_PROPERTY(QString qtVersion READ qtVersion CONSTANT)

public:
    explicit CompatCheck(QObject *parent = nullptr);

    QStringList missingDependencies() const { return m_missingDependencies; }
    bool hasPipeWire() const { return m_hasPipeWire; }
    bool hasTlp() const { return m_hasTlp; }
    bool hasPowerProfilesDaemon() const { return m_hasPowerProfilesDaemon; }
    QString sessionType() const { return m_sessionType; }
    QString qtVersion() const { return m_qtVersion; }

    void logSummary() const;

private:
    void runChecks();

    QStringList m_missingDependencies;
    QStringList m_availableServices;
    QStringList m_missingServices;
    QStringList m_availableTools;
    QString m_sessionType;
    QString m_qtVersion;
    QString m_desktopEnv;
    QString m_plasmaVersion;
    bool m_hasPipeWire = false;
    bool m_hasTlp = false;
    bool m_hasPowerProfilesDaemon = false;
};
