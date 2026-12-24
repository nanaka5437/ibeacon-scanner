#include "TestContext.h"
#include "HaReceiver.h"
#include <QTcpServer>
#include <QTcpSocket>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void onePollAtATime() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        HaReceiver ha;
        ha.setServerUrl(QString("http://127.0.0.1:%1").arg(server.serverPort()));
        ha.setAccessToken("test");
        ha.connectServer();
        for (int i = 0; i < 3; ++i) ha.pollNow();
        QTest::qWait(300);
        int connections = 0;
        while (server.nextPendingConnection()) ++connections;
        QCOMPARE(connections, 1);
        // Connecting again replaces the unanswered request.
        ha.connectServer();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->canReadLine());
        QCOMPARE(ha.statusText(), "接続中...");
        client->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\n[]");
        QTRY_VERIFY(ha.connected());
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "overlap.moc"
