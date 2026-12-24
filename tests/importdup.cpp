#include "TestContext.h"
#include "LocationHistory.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void sameRoomIsNotRepeated() {
        TestContext context;
        LocationHistory h;
        const auto rooms = [&](const QString &id) {
            QStringList list;
            h.search(id, 3);
            for (int i = h.resultCount() - 1; i >= 0; --i) {
                const auto index = h.results()->index(i);
                list << h.results()->data(index, HistoryModel::RoomRole).toString();
            }
            return list.join(",");
        };
        h.importRecord("A", "Phone", "hall", 1000);
        h.importRecord("A", "Phone", "hall", 2000);   // state repeated at the next day's start
        h.importRecord("A", "Phone", "garden", 2500);
        h.importRecord("A", "Phone", "hall", 3000);
        QCOMPARE(rooms("A"), "hall,garden,hall");
        h.importRecord("A", "Phone", "hall", 1500);   // second import with another start time
        QCOMPARE(rooms("A"), "hall,garden,hall");
        h.importRecord("B", "Watch", "hall", 1500);   // other devices are independent
        QCOMPARE(rooms("B"), "hall");
    }

    void importRefinesLiveRecord() {
        TestContext context;
        LocationHistory h;
        h.addRecord("A", "Phone", "hall");
        const qint64 actual = QDateTime::currentSecsSinceEpoch() - 60;
        h.importRecord("A", "Phone", "garden", actual - 60);
        h.importRecord("A", "Phone", "hall", actual); // the move that the live record noticed later
        h.search("A", 3);
        QCOMPARE(h.resultCount(), 2);
        const auto newest = h.results()->index(0);
        QCOMPARE(h.results()->data(newest, HistoryModel::TimestampRole).toString(),
                 QDateTime::fromSecsSinceEpoch(actual).toString("yyyy/MM/dd HH:mm:ss"));
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "importdup.moc"
