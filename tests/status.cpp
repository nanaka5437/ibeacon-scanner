#include "QmlContext.h"
#include <QQmlProperty>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void textContrastsWithHighlight() {
        QmlContext app(0);
        app.scanner.stopScan(); // shows "停止"
        auto *label = app.findText("停止");
        QVERIFY(label);
        const auto lightness = [&] { return label->property("color").value<QColor>().lightnessF(); };
        QVERIFY(QQmlProperty::write(app.window, "palette.highlightedText", QColor("#ffffff")));
        QVERIFY(QQmlProperty::write(app.window, "palette.highlight", QColor("#d8e3ff")));
        QTRY_VERIFY(lightness() < 0.3f);
        QVERIFY(QQmlProperty::write(app.window, "palette.highlight", QColor("#0078d7")));
        QTRY_VERIFY(lightness() > 0.9f);
    }
};

QTEST_MAIN(Regression)
#include "status.moc"
