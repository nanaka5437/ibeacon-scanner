#include "TestContext.h"
#include "LocationHistory.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void range() {
        TestContext context;
        LocationHistory h;
        const auto today = QDate::currentDate();
        const auto midnight = today.startOfDay().toSecsSinceEpoch();
        const auto monday = today.addDays(1 - today.dayOfWeek()).startOfDay().toSecsSinceEpoch();
        h.importRecord("A", "A", "today", midnight);
        h.importRecord("A", "A", "yesterday", midnight - 1);
        h.importRecord("B", "B", "previous", monday - 1);
        h.importRecord("B", "B", "current", monday);
        h.search("A", 1);
        QCOMPARE(h.resultCount(), 1);
        h.search("B", 2);
        QCOMPARE(h.resultCount(), 1);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "range.moc"
