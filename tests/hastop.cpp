#include "TestContext.h"
#include "HaReceiver.h"
#include <QTcpServer>
#include <QTcpSocket>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void canStopWhileRetrying() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            auto *client = server.nextPendingConnection();
            connect(client, &QTcpSocket::readyRead, client, [client] {
                client->write("HTTP/1.1 401 Unauthorized\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                client->disconnectFromHost();
            });
        });
        HaReceiver ha;
        ha.setServerUrl(QString("http://127.0.0.1:%1").arg(server.serverPort()));
        ha.setAccessToken("test");
        QVERIFY(!ha.property("active").toBool());
        ha.connectServer();
        QTRY_VERIFY(ha.statusText().startsWith("エラー"));
        QVERIFY(!ha.connected());
        QVERIFY(ha.property("active").toBool()); // still polling, so the UI must offer Stop
        ha.disconnectServer();
        QVERIFY(!ha.property("active").toBool());
        QCOMPARE(ha.statusText(), "切断");
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "hastop.moc"
