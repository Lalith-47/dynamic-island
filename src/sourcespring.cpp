#include "sourcespring.h"

#include <algorithm>
#include <cmath>

SourceSpring::StyleMult SourceSpring::styleMultipliers(const QString &style)
{
    if (style == QLatin1String("smooth")) {
        return {1.0, 1.35};
    }
    if (style == QLatin1String("bouncy")) {
        return {1.1, 0.70};
    }
    if (style == QLatin1String("snappy")) {
        return {1.5, 1.25};
    }
    return {1.0, 1.0}; // default
}

SourceSpring::SourceSpring(double initial)
    : m_value(initial)
    , m_target(initial)
{
}

void SourceSpring::snap(double value)
{
    m_value = value;
    m_target = value;
    m_velocity = 0.0;
}

bool SourceSpring::stepStructural(double dtSec, const QString &style, double speed)
{
    const double clampedDt = std::clamp(dtSec, 0.001, 0.050) * std::max(0.05, speed);
    const StyleMult m = styleMultipliers(style);

    double baseK = 280.0;
    double baseC = 24.0;
    if (m_target > m_value) {
        baseK = 380.0;
        baseC = 26.0;
    } else if (m_target < m_value) {
        baseK = 200.0;
        baseC = 28.0;
    }

    const double k = baseK * m.kMult;
    const double c = baseC * m.cMult;

    constexpr double kMaxSubstep = 0.0005;
    double remaining = clampedDt;
    while (remaining > 0.0) {
        const double h = std::min(remaining, kMaxSubstep);
        const double accel = -k * (m_value - m_target) - c * m_velocity;
        m_velocity += accel * h;
        m_value += m_velocity * h;
        if (m_value < 0.0) {
            m_value = 0.0;
            m_velocity = 0.0;
        }
        remaining -= h;
    }

    if (std::abs(m_target - m_value) < 0.01 && std::abs(m_velocity) < 0.01) {
        m_value = m_target;
        m_velocity = 0.0;
        return false;
    }
    return true;
}

bool SourceSpring::stepTab(double dtSec, double maxTab)
{
    const double clampedDt = std::clamp(dtSec, 0.001, 0.050);
    constexpr double k = 250.0;
    constexpr double c = 31.0;
    constexpr double kMaxSubstep = 0.004;

    double remaining = clampedDt;
    while (remaining > 0.0) {
        const double h = std::min(remaining, kMaxSubstep);
        const double accel = -k * (m_value - m_target) - c * m_velocity;
        m_velocity += accel * h;
        m_value += m_velocity * h;
        remaining -= h;
    }

    m_value = std::clamp(m_value, 0.0, std::max(0.0, maxTab));
    if (std::abs(m_target - m_value) < 0.0008 && std::abs(m_velocity) < 0.02) {
        m_value = m_target;
        m_velocity = 0.0;
        return false;
    }
    return true;
}
