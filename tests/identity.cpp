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
};

QTEST_GUILESS_MAIN(Regression)
#include "identity.moc"
