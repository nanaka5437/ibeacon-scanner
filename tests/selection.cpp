#include "QmlContext.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void deviceStaysSelected() {
        QmlContext app(1);
        app.history.addRecord("A", "Phone", "hall");
        app.history.addRecord("B", "Watch", "hall");
        auto *combo = app.find("ComboBox");
        QVERIFY(combo);
        QTRY_COMPARE(combo->property("count").toInt(), 2);
        QCOMPARE(combo->property("currentValue").toString(), "A");
        combo->setProperty("currentIndex", 1);
        QMetaObject::invokeMethod(combo, "activated", Q_ARG(int, 1));
        QCOMPARE(combo->property("currentValue").toString(), "B");
        app.history.addRecord("C", "Tag", "hall");
        QTRY_COMPARE(combo->property("count").toInt(), 3);
        QCOMPARE(combo->property("currentValue").toString(), "B");
        app.history.addRecord("B", "Renamed", "garden");
        QTRY_COMPARE(combo->property("currentText").toString(), "Renamed (B)");
        QCOMPARE(combo->property("currentValue").toString(), "B");
    }
};

QTEST_MAIN(Regression)
#include "selection.moc"
