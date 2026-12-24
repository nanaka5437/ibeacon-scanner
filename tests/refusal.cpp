#include "TestContext.h"
#include "MqttReceiver.h"
#include <QTcpServer>
#include <QTcpSocket>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void reasonSurvivesDisconnect() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        MqttReceiver receiver;
        receiver.setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
        const auto accept = [&](const QByteArray &reply) {
            receiver.connectBroker();
            QTRY_VERIFY(server.hasPendingConnections());
            auto *client = server.nextPendingConnection();
            QTRY_VERIFY(client->bytesAvailable() >= 14);
            client->write(QByteArray::fromHex(reply));
            client->disconnectFromHost();
            QTRY_COMPARE(client->state(), QAbstractSocket::UnconnectedState);
            QTest::qWait(100);
        };
        accept("20020004");
        QVERIFY2(receiver.statusText().startsWith("接続拒否"), qPrintable(receiver.statusText()));
        accept("20020000"); // accepted, then the broker goes away
        QVERIFY2(receiver.statusText().startsWith("エラー"), qPrintable(receiver.statusText()));
        QVERIFY(!receiver.connected());
    }

    void requestedDisconnect() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        MqttReceiver receiver;
        receiver.setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
        receiver.connectBroker();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->bytesAvailable() >= 14);
        client->write(QByteArray::fromHex("20020000"));
        QTRY_VERIFY(receiver.connected());
        receiver.disconnectBroker();
        QTRY_COMPARE(receiver.statusText(), "切断");
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "refusal.moc"
