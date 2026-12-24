#include "TestContext.h"
#include "LocationHistory.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void duplicate() {
        TestContext context;
        {
            LocationHistory h;
            h.addRecord("A", "Phone", "hall");
        }
        QSqlDatabase::removeDatabase(QSqlDatabase::defaultConnection);
        LocationHistory reopened;
        reopened.addRecord("A", "Phone", "hall");
        reopened.search("A", 3);
        QCOMPARE(reopened.resultCount(), 1);
        reopened.addRecord("A", "Phone", "garden");
        reopened.search("A", 3);
        QCOMPARE(reopened.resultCount(), 2);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "duplicate.moc"
