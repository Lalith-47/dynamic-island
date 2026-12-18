#include <QtTest>

#include "springengine.h"

class TestMotion : public QObject {
    Q_OBJECT
private slots:
    void expandOvershootAndSettle();
    void collapseOvershootAndSettle();
    void midFlightRetargetContinuity();
    void stressRun60Hz();
};

void TestMotion::expandOvershootAndSettle()
{
    // Tuned Apple-like expand spring: response=0.34s, dampingFraction=0.65
    // Gives visible overshoot inside [4%, 12%] (~6.8%) and settles within 0.60s.
    const SpringSimResult r = SpringEngine::simulateStep(186.0, 380.0, 0.31, 0.65, 1.0 / 60.0, 1.5, 1.0);
    QVERIFY(r.finite);
    QVERIFY2(r.overshootPercent >= 4.0 && r.overshootPercent <= 12.0,
             qPrintable(QStringLiteral("Expand overshoot %1% outside [4%, 12%]").arg(r.overshootPercent)));
    QVERIFY2(r.settleTimeSec <= 0.60,
             qPrintable(QStringLiteral("Expand settle %1s > 0.60s").arg(r.settleTimeSec)));
}

void TestMotion::collapseOvershootAndSettle()
{
    const SpringSimResult r = SpringEngine::simulateStep(380.0, 186.0, 0.38, 0.90, 1.0 / 60.0, 1.5, 1.0);
    QVERIFY(r.finite);
    QVERIFY2(r.overshootPercent < 3.0,
             qPrintable(QStringLiteral("Collapse overshoot %1% >= 3%").arg(r.overshootPercent)));
    QVERIFY2(r.settleTimeSec <= 0.45,
             qPrintable(QStringLiteral("Collapse settle %1s > 0.45s").arg(r.settleTimeSec)));
}

void TestMotion::midFlightRetargetContinuity()
{
    const double jump = SpringEngine::measureRetargetJump(186.0, 380.0, 220.0, 0.42, 0.65, 0.12, 1.0 / 60.0);
    QVERIFY2(jump <= 1.0,
             qPrintable(QStringLiteral("Retarget discontinuity %1 > 1.0").arg(jump)));
}

void TestMotion::stressRun60Hz()
{
    SpringValue s(186.0, 0.42, 0.65);
    const double dt = 1.0 / 60.0;
    for (int frame = 0; frame < 300; ++frame) { // 5 seconds at 60Hz
        if (frame % 30 == 0) {
            s.setTarget((frame / 30) % 2 == 0 ? 380.0 : 186.0);
        }
        s.step(dt);
        QVERIFY(std::isfinite(s.value()));
        QVERIFY(std::isfinite(s.velocity()));
        QVERIFY(s.value() > 120.0 && s.value() < 460.0);
    }
}

QTEST_MAIN(TestMotion)
#include "test_motion.moc"
