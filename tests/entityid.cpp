#include "TestContext.h"
#include "HaReceiver.h"
#include <QTcpServer>
#include <QTcpSocket>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void entityId() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        int requests = 0;
        const auto sensor = [](const QString &id, const QString &name, const QString &mac) {
            return QString(R"({"entity_id":"%1","state":"hall","attributes":{"current_mac":"%2",)"
                           R"("area_name":"hall","friendly_name":"%3 Area"}})").arg(id, mac, name);
        };
        connect(&server, &QTcpServer::newConnection, &server, [&] {
            while (auto *client = server.nextPendingConnection()) {
                connect(client, &QTcpSocket::readyRead, client, [&, client] {
                    if (!client->canReadLine()) return;
                    QByteArray body;
                    if (client->readLine().contains("/api/history/")) {
                        body = R"([[{"state":"attic","last_changed":"2026-01-02T03:04:05+00:00"}]])";
                    } else {
                        // The address changes on every request.
                        const QString mac = QString("AA:BB:CC:DD:EE:%1").arg(++requests, 2, 10, QChar('0'));
                        body = ("[" + QStringList{sensor("sensor.phone_area", "Phone", mac),
                                                  sensor("sensor.tag_area", "Tag", "11:22:33:44:55:66"),
                                                  sensor("sensor.tag_area_2", "Tag", "11:22:33:44:55:67")}
                                          .join(",") + "]").toUtf8();
                    }
                    client->readAll();
                    client->write("HTTP/1.1 200 OK\r\nConnection: close\r\nContent-Length: "
                                  + QByteArray::number(body.size()) + "\r\n\r\n" + body);
                    client->disconnectFromHost();
                });
            }
        });

        HaReceiver ha;
        ha.setServerUrl(QString("http://127.0.0.1:%1").arg(server.serverPort()));
        ha.setAccessToken("test");
        QSignalSpy locations(&ha, &HaReceiver::deviceLocationUpdated);
        QSignalSpy identified(&ha, &HaReceiver::deviceIdentified);
        QSignalSpy imported(&ha, &HaReceiver::historicalRecordReady);

        ha.pollNow();
        QTRY_COMPARE(locations.size(), 3);
        QCOMPARE(locations.first().at(0).toString(), "sensor.phone_area");
        // Devices sharing a name cannot claim the old records.
        QCOMPARE(identified.size(), 1);
        QCOMPARE(identified.first().at(0).toString(), "sensor.phone_area");
        QCOMPARE(identified.first().at(1).toString(), "Phone");

        ha.pollNow();
        QTRY_COMPARE(identified.size(), 2);
        QCOMPARE(locations.size(), 3);

        ha.importHistory(1);
        QTRY_COMPARE(imported.size(), 3);
        QTRY_VERIFY(!ha.importing());
        QStringList ids;
        for (const auto &record : imported) ids << record.at(0).toString();
        ids.sort();
        QCOMPARE(ids, QStringList({"sensor.phone_area", "sensor.tag_area", "sensor.tag_area_2"}));
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "entityid.moc"
