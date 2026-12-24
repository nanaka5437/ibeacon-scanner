#include "TestContext.h"
#include "MqttReceiver.h"
#include "RoomTracker.h"
#include <QTcpServer>

class Regression : public QObject {
    Q_OBJECT
private slots:
    void nearestAfterSettling() {
        RoomTracker rooms;
        QCOMPARE(rooms.update("A", "garage", 6, 0), "");
        QCOMPARE(rooms.update("A", "kitchen", 1, 1000), "");
        QCOMPARE(rooms.update("A", "garage", 6, 6000), "kitchen");
        // Another device settles separately.
        QCOMPARE(rooms.update("B", "garage", 1, 6000), "");
    }

    void boundaryDoesNotFlap() {
        RoomTracker rooms;
        rooms.update("A", "kitchen", 2.0, 0);
        QCOMPARE(rooms.update("A", "kitchen", 2.0, 6000), "kitchen");
        QCOMPARE(rooms.update("A", "hall", 1.7, 7000), "kitchen");  // 0.3 m closer
        QCOMPARE(rooms.update("A", "kitchen", 10.0, 8000), "hall");
        QCOMPARE(rooms.update("A", "hall", 10.0, 9000), "hall");
        QCOMPARE(rooms.update("A", "kitchen", 9.0, 10000), "hall"); // only 10 % closer
        QCOMPARE(rooms.update("A", "kitchen", 3.0, 11000), "kitchen");
    }

    void staleReceiver() {
        RoomTracker rooms;
        rooms.update("A", "kitchen", 1, 0);
        QCOMPARE(rooms.update("A", "kitchen", 1, 6000), "kitchen");
        QCOMPARE(rooms.update("A", "garage", 8, 36000), "kitchen");
        QCOMPARE(rooms.update("A", "garage", 8, 36001), "garage");
        // Every receiver lost the device, so its return settles again.
        QCOMPARE(rooms.update("A", "hall", 3, 90000), "");
        QCOMPARE(rooms.update("A", "hall", 3, 96000), "hall");
    }

    void unknownDistance() {
        RoomTracker rooms;
        rooms.update("A", "kitchen", -1, 0);
        QCOMPARE(rooms.update("A", "kitchen", -1, 6000), "kitchen");
        QCOMPARE(rooms.update("A", "garage", -1, 7000), "kitchen");
        QCOMPARE(rooms.update("A", "hall", 5, 8000), "hall");
        QCOMPARE(rooms.update("A", "kitchen", -1, 9000), "hall");
    }

    void espresensePayload() {
        TestContext context;
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        MqttReceiver receiver;
        receiver.setBrokerUrl(QString("mqtt://127.0.0.1:%1").arg(server.serverPort()));
        receiver.connectBroker();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *client = server.nextPendingConnection();
        QTRY_VERIFY(client->bytesAvailable() >= 14);
        client->write(QByteArray::fromHex("20020000" "9003000100"));
        QTRY_VERIFY(receiver.connected());

        QSignalSpy locations(&receiver, &MqttReceiver::deviceLocationUpdated);
        const auto publish = [&](const QByteArray &suffix, const QByteArray &json) {
            const QByteArray topic = "espresense/devices/tag1/" + suffix;
            const QByteArray body = QByteArray(1, '\0') + char(topic.size()) + topic + json;
            QVERIFY(body.size() < 128);
            client->write(QByteArray(1, char(0x30)) + char(body.size()) + body);
        };
        publish("garage", R"({"id":"tag1","name":"Keys","distance":7.5})");
        publish("kitchen", R"({"id":"tag1","name":"Keys","distance":1.2})");
        QTest::qWait(RoomTracker::SettleMs + 200);
        QCOMPARE(locations.size(), 0);
        publish("kitchen/report", R"({"distance":0.1})");
        publish("garage", R"({"id":"tag1","name":"Keys","distance":7.5})");
        QTRY_COMPARE(locations.size(), 1);
        QCOMPARE(locations.first().at(0).toString(), "tag1");
        QCOMPARE(locations.first().at(1).toString(), "Keys");
        QCOMPARE(locations.first().at(2).toString(), "kitchen");
    }
};

QTEST_GUILESS_MAIN(Regression)
#include "rooms.moc"
