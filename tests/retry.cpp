#include "TestContext.h"
#include "HaReceiver.h"
#include <QTcpServer>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void retry() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        HaReceiver ha;
        ha.setServerUrl(QString("http://127.0.0.1:%1").arg(server.serverPort()));
        ha.setAccessToken("test");
        ha.importHistory(1);
        ha.cancelImport();
        QVERIFY(!ha.importing());
        ha.importHistory(1);
        QTRY_VERIFY(server.hasPendingConnections());
        // The cancelled connection can also reach the server.
        auto respond = [&] {
            while (server.hasPendingConnections()) {
                auto *client = server.nextPendingConnection();
                client->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n[]");
                client->disconnectFromHost();
            }
        };
        connect(&server, &QTcpServer::newConnection, &server, respond);
        respond();
        QTRY_VERIFY_WITH_TIMEOUT(!ha.importing(), 1000);
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "retry.moc"
