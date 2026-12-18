#include "hardwaremonitor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QtGlobal>

namespace {
constexpr int kPollIntervalMs = 2000;
constexpr double kBytesPerGiB = 1024.0 * 1024.0 * 1024.0;
constexpr double kKiBPerGiB = 1024.0 * 1024.0;
} // namespace

HardwareMonitor::HardwareMonitor(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(kPollIntervalMs);
    m_timer.setTimerType(Qt::CoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, &HardwareMonitor::sampleAll);
    // Prime baseline once at startup (no timer started) so opening Hardware Monitor
    // immediately displays real CPU% and network throughput instead of 0.
    sampleAll();
}

void HardwareMonitor::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    if (m_active) {
        sampleAll();
        m_timer.start();
    } else {
        m_timer.stop();
    }
    Q_EMIT activeChanged();
}

int HardwareMonitor::severity(double pct) const
{
    if (pct > 90.0) {
        return 2;
    }
    if (pct > 75.0) {
        return 1;
    }
    return 0;
}

void HardwareMonitor::refresh()
{
    sampleAll();
}

void HardwareMonitor::sampleAll()
{
    sampleCpu();
    sampleMemory();
    sampleGpu();
    sampleDisk();
    sampleNetwork();
    Q_EMIT metricsChanged();
}

bool HardwareMonitor::readTextFile(const QString &path, QString *out)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }
    *out = QString::fromUtf8(file.readAll()).trimmed();
    return true;
}

bool HardwareMonitor::readIntFile(const QString &path, int *out)
{
    QString text;
    if (!readTextFile(path, &text)) {
        return false;
    }
    bool ok = false;
    const int val = text.toInt(&ok);
    if (!ok) {
        return false;
    }
    *out = val;
    return true;
}

bool HardwareMonitor::readUInt64File(const QString &path, quint64 *out)
{
    QString text;
    if (!readTextFile(path, &text)) {
        return false;
    }
    bool ok = false;
    const quint64 val = text.toULongLong(&ok);
    if (!ok) {
        return false;
    }
    *out = val;
    return true;
}

void HardwareMonitor::sampleCpu()
{
    QFile file(QStringLiteral("/proc/stat"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }
    const QByteArray firstLine = file.readLine().trimmed();
    if (!firstLine.startsWith("cpu ")) {
        return;
    }
    const QList<QByteArray> parts = firstLine.simplified().split(' ');
    if (parts.size() < 5) {
        return;
    }

    quint64 total = 0;
    quint64 idle = 0;
    for (qsizetype i = 1; i < parts.size(); ++i) {
        bool ok = false;
        const quint64 val = parts.at(i).toULongLong(&ok);
        if (!ok) {
            continue;
        }
        total += val;
        if (i == 4 || i == 5) { // idle + iowait
            idle += val;
        }
    }

    if (m_hasCpuBaseline) {
        const quint64 dTotal = (total >= m_prevCpuTotal) ? (total - m_prevCpuTotal) : 0;
        const quint64 dIdle = (idle >= m_prevCpuIdle) ? (idle - m_prevCpuIdle) : 0;
        if (dTotal > 0) {
            const double usage = 100.0 * (1.0 - static_cast<double>(dIdle) / static_cast<double>(dTotal));
            m_cpuPercent = qBound(0.0, usage, 100.0);
        }
    }
    m_prevCpuTotal = total;
    m_prevCpuIdle = idle;
    m_hasCpuBaseline = true;
}

void HardwareMonitor::sampleMemory()
{
    QFile file(QStringLiteral("/proc/meminfo"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    quint64 memTotalKiB = 0;
    quint64 memAvailableKiB = 0;
    bool hasAvailable = false;
    quint64 memFreeKiB = 0;
    quint64 buffersKiB = 0;
    quint64 cachedKiB = 0;

    static const QRegularExpression kWhitespace(QStringLiteral("\\s+"));
    const QList<QByteArray> lines = file.readAll().split('\n');
    for (const QByteArray &raw : lines) {
        const QString line = QString::fromUtf8(raw).trimmed();
        const QStringList parts = line.split(kWhitespace);
        if (parts.size() < 2) {
            continue;
        }
        bool ok = false;
        const quint64 val = parts.at(1).toULongLong(&ok);
        if (!ok) {
            continue;
        }
        const QString &key = parts.at(0);
        if (key == QLatin1String("MemTotal:")) {
            memTotalKiB = val;
        } else if (key == QLatin1String("MemAvailable:")) {
            memAvailableKiB = val;
            hasAvailable = true;
        } else if (key == QLatin1String("MemFree:")) {
            memFreeKiB = val;
        } else if (key == QLatin1String("Buffers:")) {
            buffersKiB = val;
        } else if (key == QLatin1String("Cached:")) {
            cachedKiB = val;
        }
    }

    if (memTotalKiB == 0) {
        return;
    }
    const quint64 availKiB = hasAvailable ? memAvailableKiB : (memFreeKiB + buffersKiB + cachedKiB);
    const quint64 usedKiB = (memTotalKiB >= availKiB) ? (memTotalKiB - availKiB) : 0;

    m_ramTotalGb = static_cast<double>(memTotalKiB) / kKiBPerGiB;
    m_ramUsedGb = static_cast<double>(usedKiB) / kKiBPerGiB;
    m_ramPercent = qBound(0.0, 100.0 * static_cast<double>(usedKiB) / static_cast<double>(memTotalKiB), 100.0);
}

void HardwareMonitor::detectIntelGpu()
{
    m_gpuProbed = true;
    m_gpuAvailable = false;
    m_gpuCardPath.clear();
    m_gpuDriver.clear();

    const QDir drmDir(QStringLiteral("/sys/class/drm"));
    if (!drmDir.exists()) {
        return;
    }

    const QStringList entries = drmDir.entryList({QStringLiteral("card*")}, QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &entry : entries) {
        if (entry.contains(QLatin1Char('-'))) {
            continue; // skip connector entries like card0-eDP-1
        }
        const QString cardPath = drmDir.filePath(entry);
        const QString driverLink = QFileInfo(cardPath + QStringLiteral("/device/driver")).symLinkTarget();
        const QString driverName = QFileInfo(driverLink).fileName();

        QString vendor;
        readTextFile(cardPath + QStringLiteral("/device/vendor"), &vendor);
        const bool isIntelVendor = vendor.compare(QLatin1String("0x8086"), Qt::CaseInsensitive) == 0;
        const bool isIntelDriver = (driverName == QLatin1String("i915") || driverName == QLatin1String("xe"));

        if (isIntelVendor || isIntelDriver) {
            m_gpuCardPath = cardPath;
            m_gpuDriver = driverName;
            m_gpuAvailable = true;
            return;
        }
    }
}

void HardwareMonitor::sampleGpu()
{
    if (!m_gpuProbed) {
        detectIntelGpu();
    }
    if (!m_gpuAvailable || m_gpuCardPath.isEmpty()) {
        m_gpuBusyPercent = -1.0;
        m_gpuFreqMhz = 0;
        m_gpuMaxFreqMhz = 0;
        return;
    }

    int curFreq = 0;
    int maxFreq = 0;
    int busyPct = -1;

    if (m_gpuDriver == QLatin1String("xe")) {
        const QString base = m_gpuCardPath + QStringLiteral("/device/tile0/gt0/freq0");
        if (!readIntFile(base + QStringLiteral("/act_freq"), &curFreq)) {
            readIntFile(base + QStringLiteral("/cur_freq"), &curFreq);
        }
        readIntFile(base + QStringLiteral("/max_freq"), &maxFreq);
        // xe does not universally expose a single sysfs busy percentage without PMU.
        if (!readIntFile(m_gpuCardPath + QStringLiteral("/device/tile0/gt0/busy_percent"), &busyPct)) {
            busyPct = -1;
        }
    } else {
        // i915 sysfs layouts vary across kernel versions.
        if (!readIntFile(m_gpuCardPath + QStringLiteral("/gt_act_freq_mhz"), &curFreq)
            && !readIntFile(m_gpuCardPath + QStringLiteral("/gt_cur_freq_mhz"), &curFreq)
            && !readIntFile(m_gpuCardPath + QStringLiteral("/gt/gt0/rps_act_freq_mhz"), &curFreq)) {
            readIntFile(m_gpuCardPath + QStringLiteral("/gt/gt0/rps_cur_freq_mhz"), &curFreq);
        }
        if (!readIntFile(m_gpuCardPath + QStringLiteral("/gt_max_freq_mhz"), &maxFreq)) {
            readIntFile(m_gpuCardPath + QStringLiteral("/gt/gt0/rps_max_freq_mhz"), &maxFreq);
        }
        if (!readIntFile(m_gpuCardPath + QStringLiteral("/gt_busy_percent"), &busyPct)
            && !readIntFile(m_gpuCardPath + QStringLiteral("/gt/gt0/busy_percent"), &busyPct)) {
            busyPct = -1;
        }
    }

    m_gpuFreqMhz = qMax(0, curFreq);
    m_gpuMaxFreqMhz = qMax(0, maxFreq);
    if (busyPct >= 0) {
        m_gpuBusyPercent = qBound(0.0, static_cast<double>(busyPct), 100.0);
    } else if (maxFreq > 0 && curFreq > 0) {
        int minFreq = 0;
        readIntFile(m_gpuCardPath + QStringLiteral("/gt_min_freq_mhz"), &minFreq);
        const int span = maxFreq - minFreq;
        const double ratio = (span > 0)
            ? static_cast<double>(curFreq - minFreq) / static_cast<double>(span)
            : static_cast<double>(curFreq) / static_cast<double>(maxFreq);
        m_gpuBusyPercent = qBound(0.0, ratio * 100.0, 100.0);
    } else {
        m_gpuBusyPercent = -1.0;
    }
}

void HardwareMonitor::sampleDisk()
{
    QStorageInfo root = QStorageInfo::root();
    root.refresh();
    if (!root.isValid() || root.bytesTotal() <= 0) {
        return;
    }

    const qint64 total = root.bytesTotal();
    const qint64 avail = root.bytesAvailable();
    const qint64 used = (total >= avail) ? (total - avail) : 0;

    m_diskTotalGb = static_cast<double>(total) / kBytesPerGiB;
    m_diskFreeGb = static_cast<double>(avail) / kBytesPerGiB;
    m_diskPercent = qBound(0.0, 100.0 * static_cast<double>(used) / static_cast<double>(total), 100.0);
}

void HardwareMonitor::sampleNetwork()
{
    const QDir netDir(QStringLiteral("/sys/class/net"));
    if (!netDir.exists()) {
        return;
    }

    quint64 rxTotal = 0;
    quint64 txTotal = 0;
    const QStringList ifaces = netDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &iface : ifaces) {
        if (iface == QLatin1String("lo")) {
            continue;
        }
        const QString statsDir = netDir.filePath(iface) + QStringLiteral("/statistics");
        quint64 rx = 0;
        quint64 tx = 0;
        if (readUInt64File(statsDir + QStringLiteral("/rx_bytes"), &rx)) {
            rxTotal += rx;
        }
        if (readUInt64File(statsDir + QStringLiteral("/tx_bytes"), &tx)) {
            txTotal += tx;
        }
    }

    if (m_hasNetBaseline && m_netTimer.isValid()) {
        const double dtSec = static_cast<double>(m_netTimer.elapsed()) / 1000.0;
        if (dtSec > 0.05) {
            const quint64 dRx = (rxTotal >= m_prevRxBytes) ? (rxTotal - m_prevRxBytes) : 0;
            const quint64 dTx = (txTotal >= m_prevTxBytes) ? (txTotal - m_prevTxBytes) : 0;
            m_netRxKbps = (static_cast<double>(dRx) / 1024.0) / dtSec;
            m_netTxKbps = (static_cast<double>(dTx) / 1024.0) / dtSec;
        }
    } else {
        m_netRxKbps = 0.0;
        m_netTxKbps = 0.0;
    }

    m_prevRxBytes = rxTotal;
    m_prevTxBytes = txTotal;
    m_hasNetBaseline = true;
    m_netTimer.restart();
}
