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
};

QTEST_GUILESS_MAIN(Regression)
#include "sort.moc"
