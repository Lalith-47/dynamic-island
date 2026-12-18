#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>

#include "sourcespring.h"

class TestGolden : public QObject {
    Q_OBJECT
private:
    static QJsonObject loadTrace(const QString &name)
    {
        const QString path = QStringLiteral(GOLDEN_DIR "/") + name + QStringLiteral(".json");
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) {
            return {};
        }
        return QJsonDocument::fromJson(f.readAll()).object();
    }

    void verifyStructural(const QString &name, const QString &style,
                          double w0, double w1, double h0, double h1,
                          int retargetFrame = -1, double retargetW = 0.0, double retargetH = 0.0)
    {
        const QJsonObject obj = loadTrace(name);
        QVERIFY2(!obj.isEmpty(), qPrintable(QStringLiteral("Missing golden trace: ") + name));
        const QJsonArray frames = obj.value(QStringLiteral("frames")).toArray();
        QVERIFY(!frames.isEmpty());

        const double dt = obj.value(QStringLiteral("dt")).toDouble(1.0 / 60.0);
        const double speed = obj.value(QStringLiteral("speed")).toDouble(1.0);

        SourceSpring ws(w0);
        SourceSpring hs(h0);
        ws.setTarget(w1);
        hs.setTarget(h1);

        double maxErr = 0.0;
        for (int i = 0; i < frames.size(); ++i) {
            const QJsonObject fr = frames.at(i).toObject();
            const int frameIdx = fr.value(QStringLiteral("frame")).toInt(i);
            if (frameIdx > 0) {
                ws.stepStructural(dt, style, speed);
                hs.stepStructural(dt, style, speed);
                if (retargetFrame > 0 && frameIdx == retargetFrame) {
                    ws.setTarget(retargetW);
                    hs.setTarget(retargetH);
                }
            }
            const double gw = fr.value(QStringLiteral("width")).toDouble();
            const double gh = fr.value(QStringLiteral("height")).toDouble();
            maxErr = std::max(maxErr, std::abs(ws.value() - gw));
            maxErr = std::max(maxErr, std::abs(hs.value() - gh));
        }

        qInfo() << name << "maxErr=" << maxErr << "frames=" << frames.size();
        QVERIFY2(maxErr <= 0.25,
                 qPrintable(QStringLiteral("%1 maxErr %2 > 0.25 px").arg(name).arg(maxErr)));
    }

private slots:
    void expandDefault() { verifyStructural(QStringLiteral("expand_default"), QStringLiteral("default"), 186, 380, 44, 184); }
    void expandSmooth() { verifyStructural(QStringLiteral("expand_smooth"), QStringLiteral("smooth"), 186, 380, 44, 184); }
    void expandBouncy() { verifyStructural(QStringLiteral("expand_bouncy"), QStringLiteral("bouncy"), 186, 380, 44, 184); }
    void expandSnappy() { verifyStructural(QStringLiteral("expand_snappy"), QStringLiteral("snappy"), 186, 380, 44, 184); }
    void collapseDefault() { verifyStructural(QStringLiteral("collapse_default"), QStringLiteral("default"), 380, 186, 184, 44); }
    void interruptRetarget() { verifyStructural(QStringLiteral("interrupt_retarget"), QStringLiteral("default"), 186, 380, 44, 184, 10, 220, 44); }

    void tabCarousel()
    {
        const QJsonObject obj = loadTrace(QStringLiteral("tab_carousel"));
        QVERIFY(!obj.isEmpty());
        const QJsonArray frames = obj.value(QStringLiteral("frames")).toArray();
        const double dt = obj.value(QStringLiteral("dt")).toDouble(1.0 / 60.0);

        SourceSpring tab(0.0);
        tab.setTarget(3.0);
        double maxErr = 0.0;
        for (int i = 0; i < frames.size(); ++i) {
            const QJsonObject fr = frames.at(i).toObject();
            const int frameIdx = fr.value(QStringLiteral("frame")).toInt(i);
            if (frameIdx > 0) {
                tab.stepTab(dt, 3.0);
            }
            const double gx = fr.contains(QStringLiteral("pos"))
                ? fr.value(QStringLiteral("pos")).toDouble()
                : fr.value(QStringLiteral("tabPos")).toDouble();
            maxErr = std::max(maxErr, std::abs(tab.value() - gx));
        }
        qInfo() << "tab_carousel maxErr=" << maxErr << "frames=" << frames.size();
        QVERIFY2(maxErr <= 0.002,
                 qPrintable(QStringLiteral("tab_carousel maxErr %1 > 0.002").arg(maxErr)));
    }
};

QTEST_MAIN(TestGolden)
#include "test_golden.moc"
