#include "QmlContext.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void selectedItemStaysChecked() {
        QmlContext app(0);
        auto *model = app.scanner.model();
        const auto choose = [&](const QString &text) -> QQuickItem * {
            for (auto *label : app.window->findChildren<QQuickItem *>())
                if (label->property("text").toString().startsWith("ソート: ")) app.click(label);
            QTest::qWait(300);
            for (auto *menu : app.window->findChildren<QObject *>()) {
                if (!menu->property("contentData").isValid() || !menu->property("opened").toBool()) continue;
                const int count = menu->property("count").toInt();
                for (int i = 0; i < count; ++i) {
                    QQuickItem *item = nullptr;
                    QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, i));
                    if (item && item->property("text").toString() == text) {
                        app.click(item);
                        QTest::qWait(300);
                        return item;
                    }
                }
            }
            return nullptr;
        };
        auto *rssi = choose("RSSI");
        QVERIFY(rssi);
        QCOMPARE(model->sortKey(), int(BeaconModel::SortByRssi));
        QVERIFY(rssi->property("checked").toBool());
        choose("RSSI");
        QVERIFY(rssi->property("checked").toBool());
        auto *ascending = choose("↑ 昇順");
        QVERIFY(ascending && ascending->property("checked").toBool());
        choose("↑ 昇順");
        QVERIFY(ascending->property("checked").toBool());
        QVERIFY(!model->sortDescending());
        auto *name = choose("名前");
        QVERIFY(name->property("checked").toBool());
        QVERIFY(!rssi->property("checked").toBool());
        // The direction flips with the key, so the menu must follow the model.
        QCOMPARE(ascending->property("checked").toBool(), !model->sortDescending());
    }
};

QTEST_MAIN(Regression)
#include "sortmenu.moc"
