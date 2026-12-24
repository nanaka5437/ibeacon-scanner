#include "QmlContext.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void labelClickSavesSetting() {
        QmlContext app(3, 2000);
        auto *mqttLabel = app.findText("起動時に自動接続する");
        QVERIFY(mqttLabel);
        app.click(mqttLabel);
        QVERIFY(app.mqtt.autoConnect());
        auto *haLabel = app.findText("起動時に自動接続する", mqttLabel);
        QVERIFY(haLabel);
        app.click(haLabel);
        QVERIFY(app.ha.autoConnect());
        auto *logLabel = app.findText("詳細ログを表示する");
        QVERIFY(logLabel);
        app.click(logLabel);
        QVERIFY(app.scanner.verboseLogging());
        app.click(logLabel);
        QVERIFY(!app.scanner.verboseLogging());
    }
};

QTEST_MAIN(Regression)
#include "settings.moc"
