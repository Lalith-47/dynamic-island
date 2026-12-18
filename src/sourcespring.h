#pragma once

#include <QString>

// Exact mathematical reproduction of the Windhawk v1.5.0 directional spring
// integrator documented in ANIMATION_INVENTORY.md.
// Semi-implicit Euler, substep <= 0.0005 s (structural) or 0.004 s (tab carousel).
class SourceSpring {
public:
    struct StyleMult {
        double kMult = 1.0;
        double cMult = 1.0;
    };

    static StyleMult styleMultipliers(const QString &style);

    explicit SourceSpring(double initial = 0.0);

    double value() const { return m_value; }
    double velocity() const { return m_velocity; }
    double target() const { return m_target; }

    void setTarget(double target) { m_target = target; }
    void snap(double value);

    // Structural directional spring (width/height):
    //   expand  (target > x): k=380, c=26
    //   collapse(target < x): k=200, c=28
    //   steady              : k=280, c=24
    //   substep <= 0.0005 s, settle |dx| < 0.01 && |v| < 0.01, clamps x >= 0.
    bool stepStructural(double dtSec, const QString &style, double speed = 1.0);

    // Tab carousel spring: k=250, c=31, substep <= 0.004 s, clamped [0, maxTab],
    // settle |dx| < 0.0008 && |v| < 0.02.
    bool stepTab(double dtSec, double maxTab);

private:
    double m_value = 0.0;
    double m_velocity = 0.0;
    double m_target = 0.0;
};
