#include "QmlContext.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void updateKeepsScrollPosition() {
        QmlContext app(0);
        auto *model = app.scanner.model();
        BeaconInfo info;
        const auto update = [&](int i, int second) {
            info.address = QString::number(i).rightJustified(2, '0');
            info.lastSeen = QDateTime::fromSecsSinceEpoch(second);
            model->updateOrAdd(info);
        };
        for (int i = 0; i < 40; ++i) update(i, i);
        auto *view = app.findView(model);
        QVERIFY(view);
        QTRY_COMPARE(view->property("count").toInt(), 40);
        QTest::qWait(100);
        view->setProperty("contentY", 1000);
        QTest::qWait(50);
        QCOMPARE(view->property("contentY").toInt(), 1000);
        update(0, 100);
        QTest::qWait(200);
        QCOMPARE(model->data(model->index(0), BeaconModel::AddressRole).toString(), "00");
        QCOMPARE(view->property("contentY").toInt(), 1000);
    }

    void equalItemsKeepOrder() {
        TestContext context;
        BeaconModel model;
        model.setSortKey(BeaconModel::SortByName);
        model.setSortDescending(true);
        BeaconInfo info;
        for (const auto *address : {"A", "B", "C"}) {
            info.address = address;
            model.updateOrAdd(info);
        }
        QTest::qWait(20);
        const auto order = [&] {
            QString result;
            for (int i = 0; i < model.rowCount(); ++i)
                result += model.data(model.index(i), BeaconModel::AddressRole).toString();
            return result;
        };
        const QString before = order();
        model.updateOrAdd(info);
        QTest::qWait(20);
        QCOMPARE(order(), before);
    }
};

QTEST_MAIN(Regression)
#include "listposition.moc"
