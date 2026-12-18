#include "springengine.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
constexpr double kMaxSubstepSec = 0.004;
constexpr double kMinResponseSec = 0.04;
constexpr double kSettleVelEps = 0.05;
constexpr double kSettlePosEps = 0.05;
} // namespace

SpringValue::SpringValue(double initial, double response, double dampingFraction)
    : m_value(initial)
    , m_target(initial)
    , m_response(std::max(kMinResponseSec, response))
    , m_dampingFraction(std::max(0.05, dampingFraction))
{
}

bool SpringValue::settled() const
{
    return std::abs(m_target - m_value) <= kSettlePosEps
        && std::abs(m_velocity) <= kSettleVelEps;
}

void SpringValue::setParams(double response, double dampingFraction)
{
    m_response = std::max(kMinResponseSec, response);
    m_dampingFraction = std::max(0.05, dampingFraction);
}

void SpringValue::setTarget(double target)
{
    // Intentionally preserve m_value and m_velocity for continuous retargeting.
    m_target = target;
}

void SpringValue::snap(double value)
{
    m_value = value;
    m_target = value;
    m_velocity = 0.0;
}

bool SpringValue::step(double dtSec)
{
    if (dtSec <= 0.0) {
        return !settled();
    }
    const double clampedDt = std::min(dtSec, 0.05);
    const double omega = (2.0 * std::numbers::pi) / m_response;
    const double stiffness = omega * omega;
    const double damping = 2.0 * m_dampingFraction * omega;

    double remaining = clampedDt;
    while (remaining > 0.0) {
        const double h = std::min(remaining, kMaxSubstepSec);
        const double disp = m_value - m_target;
        const double accel = -stiffness * disp - damping * m_velocity;
        m_velocity += accel * h;
        m_value += m_velocity * h;
        remaining -= h;
    }

    if (settled()) {
        m_value = m_target;
        m_velocity = 0.0;
        return false;
    }
    return true;
}

SpringEngine::SpringEngine(QObject *parent)
    : QObject(parent)
{
}

SpringSimResult SpringEngine::simulateStep(double from, double to, double response,
                                           double dampingFraction, double dtSec,
                                           double maxSec, double settleThreshold)
{
    SpringSimResult res;
    SpringValue spring(from, response, dampingFraction);
    spring.setTarget(to);

    const double span = to - from;
    const double absSpan = std::abs(span);
    res.maxPosition = from;
    res.minPosition = from;

    double maxOvershoot = 0.0;
    double lastUnsettledT = 0.0;

    const int steps = std::max(1, static_cast<int>(std::ceil(maxSec / dtSec)));
    res.timeSamples.reserve(steps + 1);
    res.valueSamples.reserve(steps + 1);
    res.timeSamples.push_back(0.0);
    res.valueSamples.push_back(from);

    for (int i = 1; i <= steps; ++i) {
        const double t = i * dtSec;
        spring.step(dtSec);
        const double v = spring.value();
        if (!std::isfinite(v) || !std::isfinite(spring.velocity())) {
            res.finite = false;
            break;
        }
        res.timeSamples.push_back(t);
        res.valueSamples.push_back(v);
        res.maxPosition = std::max(res.maxPosition, v);
        res.minPosition = std::min(res.minPosition, v);

        if (absSpan > 1e-6) {
            const double progress = (v - from) / span;
            if (progress > 1.0) {
                maxOvershoot = std::max(maxOvershoot, (progress - 1.0) * 100.0);
            }
        }
        if (std::abs(v - to) > settleThreshold || std::abs(spring.velocity()) > 1.0) {
            lastUnsettledT = t;
        }
    }

    res.overshootPercent = maxOvershoot;
    res.settleTimeSec = lastUnsettledT;
    return res;
}

double SpringEngine::measureRetargetJump(double from, double midTarget, double newTarget,
                                         double response, double dampingFraction,
                                         double interruptAtSec, double dtSec)
{
    SpringValue spring(from, response, dampingFraction);
    spring.setTarget(midTarget);

    const int preSteps = std::max(1, static_cast<int>(std::round(interruptAtSec / dtSec)));
    for (int i = 0; i < preSteps; ++i) {
        spring.step(dtSec);
    }

    const double beforePos = spring.value();
    const double beforeVel = spring.velocity();
    spring.setTarget(newTarget);
    const double immediatelyAfterPos = spring.value();
    const double immediatelyAfterVel = spring.velocity();

    // Instantaneous jump must be exactly 0; return max of position and velocity discontinuity.
    return std::max(std::abs(immediatelyAfterPos - beforePos),
                    std::abs(immediatelyAfterVel - beforeVel));
}

QVariantMap SpringEngine::simulate(double from, double to, double response,
                                   double dampingFraction, double maxSec) const
{
    const SpringSimResult r = simulateStep(from, to, response, dampingFraction, 1.0 / 60.0, maxSec);
    QVariantList samples;
    samples.reserve(r.timeSamples.size());
    for (int i = 0; i < r.timeSamples.size(); ++i) {
        QVariantMap pt;
        pt.insert(QStringLiteral("t"), r.timeSamples.at(i));
        pt.insert(QStringLiteral("v"), r.valueSamples.at(i));
        samples.append(pt);
    }

    QVariantMap out;
    out.insert(QStringLiteral("overshootPercent"), r.overshootPercent);
    out.insert(QStringLiteral("settleTimeSec"), r.settleTimeSec);
    out.insert(QStringLiteral("finite"), r.finite);
    out.insert(QStringLiteral("samples"), samples);
    return out;
}

double SpringEngine::stiffnessFor(double response) const
{
    const double omega = (2.0 * std::numbers::pi) / std::max(kMinResponseSec, response);
    return omega * omega;
}

double SpringEngine::dampingFor(double response, double dampingFraction) const
{
    const double omega = (2.0 * std::numbers::pi) / std::max(kMinResponseSec, response);
    return 2.0 * std::max(0.05, dampingFraction) * omega;
}
