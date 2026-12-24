#include "TestContext.h"
#include "MqttReceiver.h"

class Regression : public QObject {
    Q_OBJECT
private slots:
    void urlRoundTrip() {
        TestContext context;
        MqttReceiver receiver;
        receiver.setBrokerUrl("mqtt://[::1]:1884");
        QCOMPARE(receiver.brokerHost(), "::1");
        receiver.setBrokerUrl(receiver.brokerUrl());
        QCOMPARE(receiver.brokerHost(), "::1");
        QCOMPARE(receiver.brokerPort(), 1884);
        receiver.setBrokerUrl("192.168.1.2");
        QCOMPARE(receiver.brokerUrl(), "mqtt://192.168.1.2:1883");
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "ipv6.moc"
