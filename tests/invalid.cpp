#include "TestContext.h"
#include "HaReceiver.h"
#include <QTcpServer>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void invalid() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        HaReceiver ha;
        ha.setServerUrl(QString("http://127.0.0.1:%1").arg(server.serverPort()));
        ha.setAccessToken("test");
        ha.connectServer();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->canReadLine());
        client->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\n{}");
        client->disconnectFromHost();
        QTRY_VERIFY(ha.connected() || ha.statusText().startsWith("エラー"));
        QVERIFY(!ha.connected());
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "invalid.moc"
