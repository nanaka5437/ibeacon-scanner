#pragma once
#include <QHash>
#include <QString>
#include <limits>

// ESPresense は同じ端末を複数の受信機が別々に報告するため、最も近い受信機の部屋を選ぶ。
// 時刻は単調増加するミリ秒で渡す。
class RoomTracker {
public:
    // 受信機の報告間隔は既定で5秒。全受信機の報告が揃うまで最初の判定を待つ
    static constexpr qint64 SettleMs = 6000;
    // この時間報告のない受信機は候補から外す
    static constexpr qint64 StaleMs = 30000;
    // 境界付近で行き来しないよう、これだけ近い場合だけ部屋を切り替える
    static constexpr double MinCloserMeters = 0.5;
    static constexpr double MaxDistanceRatio = 0.8;

    // 現在の部屋を返す。まだ判定できない場合は空文字列。distance が負なら距離不明
    QString update(const QString &deviceId, const QString &room, double distance, qint64 nowMs) {
        removeStale(nowMs);
        const bool isNew = !m_devices.contains(deviceId);
        Device &device = m_devices[deviceId];
        if (isNew) device.firstSeenMs = nowMs;
        device.readings[room] = {distance < 0 ? std::numeric_limits<double>::infinity() : distance, nowMs};

        if (device.room.isEmpty() && nowMs - device.firstSeenMs < SettleMs) return {};

        auto nearest = device.readings.cbegin();
        for (auto it = device.readings.cbegin(); it != device.readings.cend(); ++it) {
            if (it->distance < nearest->distance) nearest = it;
        }
        const auto current = device.readings.constFind(device.room);
        if (current == device.readings.cend()
            || (nearest->distance + MinCloserMeters <= current->distance
                && nearest->distance <= current->distance * MaxDistanceRatio
                && nearest->distance < current->distance))
            device.room = nearest.key();
        return device.room;
    }

    void clear() { m_devices.clear(); }

private:
    struct Reading {
        double distance;
        qint64 timeMs;
    };
    struct Device {
        QHash<QString, Reading> readings;
        QString room;
        qint64 firstSeenMs = 0;
    };

    void removeStale(qint64 nowMs) {
        m_devices.removeIf([nowMs](QHash<QString, Device>::iterator device) {
            device->readings.removeIf([nowMs](QHash<QString, Reading>::iterator reading) {
                return nowMs - reading->timeMs > StaleMs;
            });
            return device->readings.isEmpty();
        });
    }

    QHash<QString, Device> m_devices;
};
