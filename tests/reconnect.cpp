#include "TestContext.h"
#include "MqttReceiver.h"
#include <QTcpServer>
#include <QTcpSocket>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void retryReplacesPendingConnection() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        MqttReceiver receiver;
        receiver.setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
        receiver.connectBroker();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *silent = server.nextPendingConnection();
        QTRY_VERIFY(silent->bytesAvailable() >= 14); // CONNECT arrived, no CONNACK sent
        receiver.connectBroker();
        QCOMPARE(receiver.statusText(), "接続中...");
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->bytesAvailable() >= 14);
        client->write(QByteArray::fromHex("20020000"));
        QTRY_VERIFY(receiver.connected());
        QTRY_COMPARE(silent->state(), QAbstractSocket::UnconnectedState);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "reconnect.moc"
