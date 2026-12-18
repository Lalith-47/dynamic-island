#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

// Unit-mass SwiftUI spring integrator (k = (2*pi/response)^2, c = 4*pi*dampingFraction/response).
// Carries velocity across mid-flight retargeting so interrupted transitions never jump.
class SpringValue {
public:
    SpringValue(double initial = 0.0, double response = 0.42, double dampingFraction = 0.65);

    double value() const { return m_value; }
    double velocity() const { return m_velocity; }
    double target() const { return m_target; }
    double response() const { return m_response; }
    double dampingFraction() const { return m_dampingFraction; }
    bool settled() const;

    void setParams(double response, double dampingFraction);
    void setTarget(double target);
    void snap(double value);

    // Advances the spring by dt seconds using semi-implicit Euler substepping (<= 4ms).
    // Returns true if still moving.
    bool step(double dtSec);

private:
    double m_value;
    double m_velocity = 0.0;
    double m_target;
    double m_response;
    double m_dampingFraction;
};

struct SpringSimResult {
    double overshootPercent = 0.0;
    double settleTimeSec = 0.0;
    double maxPosition = 0.0;
    double minPosition = 0.0;
    bool finite = true;
    QVector<double> timeSamples;
    QVector<double> valueSamples;
};

class SpringEngine : public QObject {
    Q_OBJECT
public:
    explicit SpringEngine(QObject *parent = nullptr);

    // Analytical / numerical simulation helper for tests, AnimLab, and MOTION_REPORT.md.
    static SpringSimResult simulateStep(double from, double to, double response,
                                        double dampingFraction, double dtSec = 1.0 / 60.0,
                                        double maxSec = 1.5, double settleThreshold = 0.5);

    // Verifies mid-flight retargeting continuity (max single-frame position delta when retargeted).
    static double measureRetargetJump(double from, double midTarget, double newTarget,
                                      double response, double dampingFraction,
                                      double interruptAtSec = 0.12, double dtSec = 1.0 / 60.0);

    // QML-accessible simulation returning {overshootPercent, settleTimeSec, samples:[{t,v}]}
    Q_INVOKABLE QVariantMap simulate(double from, double to, double response,
                                     double dampingFraction, double maxSec = 1.0) const;

    Q_INVOKABLE double stiffnessFor(double response) const;
    Q_INVOKABLE double dampingFor(double response, double dampingFraction) const;
};
