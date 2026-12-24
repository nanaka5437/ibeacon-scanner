#include "QmlContext.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void opensBelowButton() {
        QmlContext app(0);
        QQuickItem *label = nullptr;
        for (auto *item : app.window->findChildren<QQuickItem *>())
            if (item->property("text").toString().startsWith("ソート: ")) label = item;
        QVERIFY(label);
        app.click(label);
        QTest::qWait(300);
        QObject *menu = nullptr;
        for (auto *object : app.window->findChildren<QObject *>())
            if (object->property("contentData").isValid() && object->property("opened").toBool()) menu = object;
        QVERIFY(menu);
        QCOMPARE(menu->property("x").toReal(), 0.0);
        QCOMPARE(menu->property("y").toReal(), label->parentItem()->height());
        for (int i = 0; i < menu->property("count").toInt(); ++i) {
            QQuickItem *item = nullptr;
            QMetaObject::invokeMethod(menu, "itemAt", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, i));
            QVERIFY(item && item->width() >= item->implicitWidth());
        }
    }
};

QTEST_MAIN(Regression)
#include "menuposition.moc"
