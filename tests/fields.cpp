#include <QtTest>
#include "AndroidScanFields.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void fields() {
        QCOMPARE(androidScanFields("AA\nA\nB\n-62\nAQID"),
                 QStringList({"AA", "A\nB", "-62", "AQID"}));
        QCOMPARE(androidScanFields("\nSCAN_FAILED\n2\n"),
                 QStringList({"", "SCAN_FAILED", "2", ""}));
        QCOMPARE(androidScanFields("AA\n\n-70\n"),
                 QStringList({"AA", "", "-70", ""}));
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "fields.moc"
