#include "TestContext.h"
#include "MqttReceiver.h"
#include <QTcpServer>
#include <memory>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void shutdown() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        auto receiver = std::make_unique<MqttReceiver>();
        receiver->setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
        receiver->connectBroker();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->bytesAvailable() >= 14);
        client->write(QByteArray::fromHex("20020000"));
        QTRY_VERIFY(receiver->connected());
        QSignalSpy changes(receiver.get(), &MqttReceiver::statusTextChanged);
        receiver.reset();
        QCOMPARE(changes.size(), 0);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "shutdown.moc"
