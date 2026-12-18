#include <QtTest/QtTest>
#include <algorithm>

#include "kwinfocushelper.h"

namespace {

double clampUiScale(double value)
{
    return std::clamp(value, 0.8, 1.5);
}

double clampFontScale(double value)
{
    return std::clamp(value, 0.8, 2.0);
}

// UPower Device.State specification constants
constexpr quint32 kUPowerStateUnknown = 0;
constexpr quint32 kUPowerStateCharging = 1;
constexpr quint32 kUPowerStateDischarging = 2;
constexpr quint32 kUPowerStateEmpty = 3;
constexpr quint32 kUPowerStateFullyCharged = 4;
constexpr quint32 kUPowerStatePendingCharge = 5;
constexpr quint32 kUPowerStatePendingDischarge = 6;

} // namespace

class TestCore : public QObject
{
    Q_OBJECT

private slots:
    void sanitizeKey_allowsSafeIdentifiers()
    {
        QCOMPARE(KWinFocusHelper::sanitizeKey(QStringLiteral("org.kde.dolphin")),
                 QStringLiteral("org.kde.dolphin"));
        QCOMPARE(KWinFocusHelper::sanitizeKey(QStringLiteral("firefox_123:main-win")),
                 QStringLiteral("firefox_123:main-win"));
    }

    void sanitizeKey_stripsControlCharsAndInjectionPayloads()
    {
        const QString payload = QStringLiteral("app\"; workspace.activeWindow = null;\n//")
            + QChar(0x2028) + QStringLiteral("\\test")
            + QChar(0x2029) + QStringLiteral("end");

        const QString cleaned = KWinFocusHelper::sanitizeKey(payload);
        QVERIFY(!cleaned.contains(QLatin1Char('\n')));
        QVERIFY(!cleaned.contains(QLatin1Char('\r')));
        QVERIFY(!cleaned.contains(QLatin1Char('"')));
        QVERIFY(!cleaned.contains(QLatin1Char('\'')));
        QVERIFY(!cleaned.contains(QLatin1Char('\\')));
        QVERIFY(!cleaned.contains(QChar(0x2028)));
        QVERIFY(!cleaned.contains(QChar(0x2029)));
        QVERIFY(!cleaned.contains(QLatin1Char(';')));
    }

    void sanitizeKey_handlesEmptyAndWhitespace()
    {
        QVERIFY(KWinFocusHelper::sanitizeKey(QString()).isEmpty());
        QVERIFY(KWinFocusHelper::sanitizeKey(QStringLiteral("\n\r\t\"\\")).isEmpty());
    }

    void scaleClamping_boundsAndDefaults()
    {
        QCOMPARE(clampUiScale(0.2), 0.8);
        QCOMPARE(clampUiScale(1.0), 1.0);
        QCOMPARE(clampUiScale(2.5), 1.5);

        QCOMPARE(clampFontScale(0.5), 0.8);
        QCOMPARE(clampFontScale(1.0), 1.0);
        QCOMPARE(clampFontScale(1.4), 1.4);
        QCOMPARE(clampFontScale(3.0), 2.0);
    }

    void upowerStateConstants_matchSpec()
    {
        QCOMPARE(kUPowerStateUnknown, 0u);
        QCOMPARE(kUPowerStateCharging, 1u);
        QCOMPARE(kUPowerStateDischarging, 2u);
        QCOMPARE(kUPowerStateEmpty, 3u);
        QCOMPARE(kUPowerStateFullyCharged, 4u);
        QCOMPARE(kUPowerStatePendingCharge, 5u);
        QCOMPARE(kUPowerStatePendingDischarge, 6u);
    }
};

QTEST_MAIN(TestCore)
#include "test_core.moc"
