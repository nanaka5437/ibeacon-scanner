#include "TestContext.h"
#include "MqttReceiver.h"
#include <QTcpServer>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void topic() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        MqttReceiver receiver;
        receiver.setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
        receiver.connectBroker();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->bytesAvailable() >= 14);
        client->readAll();
        client->write(QByteArray::fromHex("20020000"));
        QTRY_VERIFY(client->bytesAvailable() >= 5);
        client->readAll();
        client->write(QByteArray::fromHex("9003000100"));
        QSignalSpy locations(&receiver, &MqttReceiver::deviceLocationUpdated);
        const QByteArray topic = "espresense/devices/tag1/kitchen";
        QByteArray body(1, '\0');
        body += char(topic.size());
        body += topic;
        body += R"({"room":"kitchen","distance":1.2})";
        client->write(QByteArray(1, char(0x30)) + char(body.size()) + body);
        QTRY_COMPARE(locations.size(), 1);
        QCOMPARE(locations.first().at(0).toString(), "tag1");
        QCOMPARE(locations.first().at(2).toString(), "kitchen");
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "topic.moc"
