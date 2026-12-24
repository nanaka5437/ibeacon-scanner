#include "TestContext.h"
#include "LocationHistory.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void identity() {
        TestContext context;
        LocationHistory h;
        h.addRecord("A", "Phone", "kitchen");
        h.addRecord("B", "Phone", "garden");
        QCOMPARE(h.knownDevices().size(), 2);
        h.addRecord("A", "Renamed", "hall");
        QCOMPARE(h.knownDevices().size(), 2);
        h.search("A", 3);
        QCOMPARE(h.resultCount(), 2);
        h.search("B", 3);
        QCOMPARE(h.resultCount(), 1);
    }

    void adoptLegacy() {
        TestContext context;
        LocationHistory h;
        h.addRecord("AA:BB:CC:DD:EE:01", "iPhone", "hall");
        h.addRecord("AA:BB:CC:DD:EE:02", "iPhone", "kitchen");
        h.addRecord("unavailable", "iPhone", "garden");
        h.addRecord("AA:BB:CC:DD:EE:03", "Watch", "hall");
        h.addRecord("apple:1005:9-26", "iPhone", "garage"); // MQTT device
        QCOMPARE(h.knownDevices().size(), 5);
        h.adoptLegacyRecords("sensor.iphone_area", "iPhone");
        QCOMPARE(h.knownDevices().size(), 3);
        h.search("sensor.iphone_area", 3);
        QCOMPARE(h.resultCount(), 3);
        h.search("AA:BB:CC:DD:EE:03", 3);
        QCOMPARE(h.resultCount(), 1);
        h.search("apple:1005:9-26", 3);
        QCOMPARE(h.resultCount(), 1);
        h.addRecord("sensor.iphone_area", "iPhone", "office");
        QCOMPARE(h.knownDevices().size(), 3);
        h.search("sensor.iphone_area", 3);
        QCOMPARE(h.resultCount(), 4);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "identity.moc"
