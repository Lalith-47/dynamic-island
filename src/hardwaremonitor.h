#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

/**
 * Lightweight system resource monitor (CPU, RAM, Intel GPU, disk, network).
 *
 * The polling timer (2000ms) runs ONLY while active == true, guaranteeing
 * zero CPU wakeups when the hardware view is hidden.
 */
class HardwareMonitor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(double cpuPercent READ cpuPercent NOTIFY metricsChanged)
    Q_PROPERTY(double ramPercent READ ramPercent NOTIFY metricsChanged)
    Q_PROPERTY(double ramUsedGb READ ramUsedGb NOTIFY metricsChanged)
    Q_PROPERTY(double ramTotalGb READ ramTotalGb NOTIFY metricsChanged)
    Q_PROPERTY(bool gpuAvailable READ gpuAvailable NOTIFY metricsChanged)
    Q_PROPERTY(double gpuBusyPercent READ gpuBusyPercent NOTIFY metricsChanged)
    Q_PROPERTY(int gpuFreqMhz READ gpuFreqMhz NOTIFY metricsChanged)
    Q_PROPERTY(int gpuMaxFreqMhz READ gpuMaxFreqMhz NOTIFY metricsChanged)
    Q_PROPERTY(QString gpuDriver READ gpuDriver NOTIFY metricsChanged)
    Q_PROPERTY(double diskPercent READ diskPercent NOTIFY metricsChanged)
    Q_PROPERTY(double diskFreeGb READ diskFreeGb NOTIFY metricsChanged)
    Q_PROPERTY(double diskTotalGb READ diskTotalGb NOTIFY metricsChanged)
    Q_PROPERTY(double netRxKbps READ netRxKbps NOTIFY metricsChanged)
    Q_PROPERTY(double netTxKbps READ netTxKbps NOTIFY metricsChanged)

public:
    explicit HardwareMonitor(QObject *parent = nullptr);

    bool active() const { return m_active; }
    void setActive(bool active);

    double cpuPercent() const { return m_cpuPercent; }
    double ramPercent() const { return m_ramPercent; }
    double ramUsedGb() const { return m_ramUsedGb; }
    double ramTotalGb() const { return m_ramTotalGb; }
    bool gpuAvailable() const { return m_gpuAvailable; }
    double gpuBusyPercent() const { return m_gpuBusyPercent; }
    int gpuFreqMhz() const { return m_gpuFreqMhz; }
    int gpuMaxFreqMhz() const { return m_gpuMaxFreqMhz; }
    QString gpuDriver() const { return m_gpuDriver; }
    double diskPercent() const { return m_diskPercent; }
    double diskFreeGb() const { return m_diskFreeGb; }
    double diskTotalGb() const { return m_diskTotalGb; }
    double netRxKbps() const { return m_netRxKbps; }
    double netTxKbps() const { return m_netTxKbps; }

    /** Returns 0 (normal), 1 (amber, >75%), or 2 (red, >90%). */
    Q_INVOKABLE int severity(double pct) const;
    Q_INVOKABLE void refresh();

Q_SIGNALS:
    void activeChanged();
    void metricsChanged();

private:
    void sampleAll();
    void sampleCpu();
    void sampleMemory();
    void sampleGpu();
    void sampleDisk();
    void sampleNetwork();
    void detectIntelGpu();

    static bool readTextFile(const QString &path, QString *out);
    static bool readIntFile(const QString &path, int *out);
    static bool readUInt64File(const QString &path, quint64 *out);

    bool m_active = false;
    QTimer m_timer;

    // CPU baseline
    bool m_hasCpuBaseline = false;
    quint64 m_prevCpuTotal = 0;
    quint64 m_prevCpuIdle = 0;

    // Network baseline
    bool m_hasNetBaseline = false;
    quint64 m_prevRxBytes = 0;
    quint64 m_prevTxBytes = 0;
    QElapsedTimer m_netTimer;

    // Intel GPU sysfs discovery
    bool m_gpuProbed = false;
    bool m_gpuAvailable = false;
    QString m_gpuCardPath;
    QString m_gpuDriver;

    // Current metrics
    double m_cpuPercent = 0.0;
    double m_ramPercent = 0.0;
    double m_ramUsedGb = 0.0;
    double m_ramTotalGb = 0.0;
    double m_gpuBusyPercent = -1.0;
    int m_gpuFreqMhz = 0;
    int m_gpuMaxFreqMhz = 0;
    double m_diskPercent = 0.0;
    double m_diskFreeGb = 0.0;
    double m_diskTotalGb = 0.0;
    double m_netRxKbps = 0.0;
    double m_netTxKbps = 0.0;
};
