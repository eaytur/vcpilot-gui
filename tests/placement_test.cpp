#include "widgets/placement.hpp"

#include <QTest>

class PlacementTest : public QObject {
    Q_OBJECT

    const QRect area_{0, 0, 1920, 1040};
    const QSize size_{256, 120};

private slots:
    void returnsToTheSameSpot() {
        for (const QPoint spot :
             {QPoint(16, 16), QPoint(1600, 30), QPoint(900, 700), QPoint(0, 920)}) {
            const auto place = placeOf({spot, size_}, area_, "A");
            QCOMPARE(placeFromJson(toJson(place)), place);
            QCOMPARE(positionFor(place, size_, area_), spot);
        }
    }

    void worksOnAScreenLeftOfTheMainOne() {
        const QRect area(-2560, -200, 2560, 1400);
        const QPoint spot(-2500, 900);
        QCOMPARE(positionFor(placeOf({spot, size_}, area, "A"), size_, area), spot);
    }

    void staysInItsCornerWhenTheResolutionChanges() {
        const auto place = placeOf({QPoint(1920 - 256 - 16, 1040 - 120 - 16), size_}, area_, "A");
        QCOMPARE(positionFor(place, size_, {0, 0, 2560, 1400}),
                 QPoint(2560 - 256 - 16, 1400 - 120 - 16));
    }

    void neverLeavesTheScreen() {
        const QRect small(0, 0, 800, 600);
        const auto place = placeOf({QPoint(830, 500), size_}, area_, "A");
        QVERIFY(small.contains(QRect(positionFor(place, size_, small), size_)));
    }

    void showsTheUpperLeftPartOfATooLargeWidget() {
        QCOMPARE(positionFor({.screen = "A", .right = true, .bottom = true}, {900, 700},
                             {0, 0, 800, 600}),
                 QPoint(0, 0));
    }

    void snapsToEdgesAndNeighbours() {
        QCOMPARE(snapped({QPoint(22, 10), size_}, area_, {}), QPoint(16, 16));
        const QRect neighbour(400, 300, 256, 120);
        QCOMPARE(snapped({QPoint(405, 430), size_}, area_, {neighbour}), QPoint(400, 436));
        QCOMPARE(snapped({QPoint(700, 700), size_}, area_, {neighbour}), QPoint(700, 700));
    }

    void newWidgetsDoNotCoverOthers() {
        QList<QRect> taken;
        for (int i = 0; i < 12; ++i) {
            const QRect spot(freeSpot(size_, area_, taken), size_);
            QVERIFY(area_.contains(spot));
            for (const auto& other : taken) QVERIFY(!other.intersects(spot));
            taken.append(spot);
        }
    }
};

QTEST_GUILESS_MAIN(PlacementTest)
#include "placement_test.moc"
