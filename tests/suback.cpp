#include "TestContext.h"
#include "MqttReceiver.h"
#include <QTcpServer>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void suback() {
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
        client->write(QByteArray::fromHex("9003000180"));
        QTRY_VERIFY_WITH_TIMEOUT(receiver.statusText().contains("拒否"), 1000);
        QVERIFY(!receiver.connected());
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "suback.moc"
