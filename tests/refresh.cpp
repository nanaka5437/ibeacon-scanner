#include "TestContext.h"
#include "BeaconScanner.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void refresh() {
        TestContext context;
        BeaconModel model;
        BeaconInfo info;
        info.address = "AA";
        info.lastSeen = QDateTime::fromSecsSinceEpoch(10);
        info.rssi = -40;
        model.updateOrAdd(info, 30000);
        info.rssi = -70;
        info.lastSeen = info.lastSeen.addSecs(5);
        model.updateOrAdd(info, 30000);
        QCOMPARE(model.data(model.index(0), BeaconModel::RssiRole).toInt(), -40);
        info.lastSeen = info.lastSeen.addSecs(25);
        model.updateOrAdd(info, 30000);
        QCOMPARE(model.data(model.index(0), BeaconModel::RssiRole).toInt(), -70);
        info.lastSeen = info.lastSeen.addSecs(5);
        info.rssi = -45;
        model.updateOrAdd(info, 5000);
        QCOMPARE(model.data(model.index(0), BeaconModel::RssiRole).toInt(), -45);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "refresh.moc"
