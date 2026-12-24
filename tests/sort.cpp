#include "TestContext.h"
#include "BeaconScanner.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void sort() {
        TestContext context;
        BeaconModel model;
        BeaconInfo a, b;
        a.address = "A";
        b.address = "B";
        a.rssi = -80;
        b.rssi = -40;
        a.lastSeen = QDateTime::fromSecsSinceEpoch(10);
        b.lastSeen = a.lastSeen.addSecs(1);
        model.updateOrAdd(b);
        model.updateOrAdd(a);
        for (auto key : {BeaconModel::SortByRssi, BeaconModel::SortByLastSeen}) {
            model.setSortKey(key);
            model.setSortDescending(false);
            QCOMPARE(model.data(model.index(0), BeaconModel::AddressRole).toString(), "A");
            model.setSortDescending(true);
            QCOMPARE(model.data(model.index(0), BeaconModel::AddressRole).toString(), "B");
        }
    }

    void defaultOrder() {
        TestContext context;
        BeaconModel model;
        BeaconInfo older, newer;
        older.address = older.name = "A";
        newer.address = newer.name = "B";
        older.rssi = -80;
        newer.rssi = -40;
        older.lastSeen = QDateTime::fromSecsSinceEpoch(10);
        newer.lastSeen = older.lastSeen.addSecs(1);
        model.updateOrAdd(older);
        model.updateOrAdd(newer);
        const auto first = [&] {
            return model.data(model.index(0), BeaconModel::AddressRole).toString();
        };
        QTRY_COMPARE(first(), "B");
        QVERIFY(model.sortDescending());
        model.setSortKey(BeaconModel::SortByName);
        QVERIFY(!model.sortDescending());
        QCOMPARE(first(), "A");
        model.setSortKey(BeaconModel::SortByRssi);
        QVERIFY(model.sortDescending());
        QCOMPARE(first(), "B");
    }

    void legacySettings_data() {
        QTest::addColumn<int>("key");
        QTest::addColumn<bool>("saved");
        QTest::addColumn<bool>("expected");
        QTest::newRow("strongest first") << int(BeaconModel::SortByRssi) << false << true;
        QTest::newRow("oldest first") << int(BeaconModel::SortByLastSeen) << true << false;
        QTest::newRow("name ascending") << int(BeaconModel::SortByName) << false << false;
    }

    void legacySettings() {
        QFETCH(int, key);
        QFETCH(bool, saved);
        QFETCH(bool, expected);
        TestContext context;
        QSettings().setValue("beacon/sortKey", key);
        QSettings().setValue("beacon/sortDescending", saved);
        // The second start must not convert the setting again.
        for (int start = 0; start < 2; ++start) {
            BeaconModel model;
            QCOMPARE(model.sortKey(), key);
            QCOMPARE(model.sortDescending(), expected);
        }
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "sort.moc"
