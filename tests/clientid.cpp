#include "TestContext.h"
#include "MqttReceiver.h"
#include <QTcpServer>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void clientId() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        MqttReceiver first, second;
        QList<QByteArray> ids;
        for (auto *receiver : {&first, &second}) {
            receiver->setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
            receiver->connectBroker();
            QTRY_VERIFY(server.hasPendingConnections());
            auto *client = server.nextPendingConnection();
            QTRY_VERIFY(client->bytesAvailable() >= 14);
            const auto header = client->read(14);
            const int size = quint8(header[12]) * 256 + quint8(header[13]);
            QVERIFY(size > 0 && size <= 23);
            QTRY_VERIFY(client->bytesAvailable() >= size);
            ids.append(client->read(size));
        }
        QVERIFY(ids[0] != ids[1]);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "clientid.moc"
