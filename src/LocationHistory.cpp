#include "LocationHistory.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>

// --- HistoryModel ---

HistoryModel::HistoryModel(QObject *parent) : QAbstractListModel(parent) {}

int HistoryModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_records.size();
}

QVariant HistoryModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_records.size()) return {};
    const auto &r = m_records.at(index.row());
    switch (role) {
    case TimestampRole:  return r.timestamp.toString("yyyy/MM/dd HH:mm:ss");
    case RoomRole:       return r.room;
    case DeviceNameRole: return r.deviceName;
    }
    return {};
}

QHash<int, QByteArray> HistoryModel::roleNames() const {
    return {
        {TimestampRole,  "timestamp"},
        {RoomRole,       "room"},
        {DeviceNameRole, "deviceName"},
    };
}

void HistoryModel::setRecords(const QList<HistoryRecord> &records) {
    beginResetModel();
    m_records = records;
    endResetModel();
}

// --- LocationHistory ---

LocationHistory::LocationHistory(QObject *parent) : QObject(parent) {
    initDb();
    loadKnownDevices();
}

void LocationHistory::initDb() {
    const QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);

    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName(path + "/location_history.db");
    if (!m_db.open()) {
        qWarning() << "DB open failed:" << m_db.lastError().text();
        return;
    }

    QSqlQuery q(m_db);
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS location_history (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            device_id   TEXT NOT NULL,
            device_name TEXT,
            room        TEXT NOT NULL,
            timestamp   INTEGER NOT NULL
        )
    )");
    q.exec("CREATE INDEX IF NOT EXISTS idx_device_ts ON location_history(device_id, timestamp)");
}

void LocationHistory::loadKnownDevices() {
    QSqlQuery q(m_db);
    q.exec("SELECT DISTINCT device_id FROM location_history ORDER BY device_id");
    while (q.next())
        updateDevice(q.value(0).toString());
}

void LocationHistory::updateDevice(const QString &id) {
    QSqlQuery q(m_db);
    q.prepare("SELECT device_name FROM location_history WHERE device_id = ? "
              "ORDER BY timestamp DESC, id DESC LIMIT 1");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return;
    const QString name = q.value(0).toString();
    const QString label = name.isEmpty() || name == id ? id : name + " (" + id + ")";
    const QVariantMap item{{"label", label}, {"deviceId", id}};
    const int index = m_deviceIndices.value(id, -1);
    if (index < 0) {
        m_deviceIndices.insert(id, m_knownDevices.size());
        m_knownDevices.append(item);
    } else {
        if (m_knownDevices.at(index) == item) return;
        m_knownDevices[index] = item;
    }
    emit knownDevicesChanged();
}

void LocationHistory::addRecord(const QString &deviceId, const QString &deviceName,
                                const QString &room) {
    if (deviceId.isEmpty() || room.isEmpty()) return;
    QSqlQuery q(m_db);
    if (!m_lastRoom.contains(deviceId)) {
        q.prepare("SELECT room FROM location_history WHERE device_id = ? "
                  "ORDER BY timestamp DESC, id DESC LIMIT 1");
        q.addBindValue(deviceId);
        if (!q.exec()) {
            qWarning() << "Room lookup failed:" << q.lastError().text();
            return;
        }
        if (q.next()) m_lastRoom.insert(deviceId, q.value(0).toString());
        q.finish();
    }
    if (m_lastRoom.value(deviceId) == room) return;

    q.prepare("INSERT INTO location_history (device_id, device_name, room, timestamp) "
              "VALUES (?, ?, ?, ?)");
    q.addBindValue(deviceId);
    q.addBindValue(deviceName);
    q.addBindValue(room);
    q.addBindValue(QDateTime::currentSecsSinceEpoch());
    if (!q.exec()) {
        qWarning() << "Insert failed:" << q.lastError().text();
        return;
    }

    m_lastRoom.insert(deviceId, room);

    if (q.numRowsAffected() > 0)
        updateDevice(deviceId);
}

void LocationHistory::importRecord(const QString &deviceId, const QString &deviceName,
                                   const QString &room, qint64 timestamp) {
    if (deviceId.isEmpty() || room.isEmpty()) return;

    QSqlQuery q(m_db);
    m_lastRoom.remove(deviceId);

    // HA は取得期間の開始時点の状態も返すため、部屋が変わっていない記録は追加しない
    q.prepare("SELECT room FROM location_history WHERE device_id = ? AND timestamp <= ? "
              "ORDER BY timestamp DESC, id DESC LIMIT 1");
    q.addBindValue(deviceId);
    q.addBindValue(timestamp);
    if (q.exec() && q.next() && q.value(0).toString() == room) return;

    // 直後の記録が同じ部屋なら同じ移動を遅れて検知したものなので、実際の時刻に直す
    q.prepare("SELECT id, room FROM location_history WHERE device_id = ? AND timestamp > ? "
              "ORDER BY timestamp, id LIMIT 1");
    q.addBindValue(deviceId);
    q.addBindValue(timestamp);
    if (q.exec() && q.next() && q.value(1).toString() == room) {
        const qint64 id = q.value(0).toLongLong();
        q.prepare("UPDATE location_history SET timestamp = ? WHERE id = ?");
        q.addBindValue(timestamp);
        q.addBindValue(id);
        if (!q.exec())
            qWarning() << "importRecord failed:" << q.lastError().text();
        return;
    }

    // 同一デバイス・同一タイムスタンプのレコードが既に存在する場合はスキップ
    q.prepare(R"(
        INSERT INTO location_history (device_id, device_name, room, timestamp)
        SELECT ?, ?, ?, ?
        WHERE NOT EXISTS (
            SELECT 1 FROM location_history WHERE device_id = ? AND timestamp = ?
        )
    )");
    q.addBindValue(deviceId);
    q.addBindValue(deviceName);
    q.addBindValue(room);
    q.addBindValue(timestamp);
    q.addBindValue(deviceId);
    q.addBindValue(timestamp);
    if (!q.exec()) {
        qWarning() << "importRecord failed:" << q.lastError().text();
        return;
    }

    if (q.numRowsAffected() > 0)
        updateDevice(deviceId);
}

void LocationHistory::adoptLegacyRecords(const QString &deviceId, const QString &deviceName) {
    if (deviceId.isEmpty() || deviceName.isEmpty() || m_adoptedIds.contains(deviceId)) return;

    // 旧版の HA 連携は current_mac を device_id にしていた。MQTT の ID はこの形式にならない
    QSqlQuery q(m_db);
    q.prepare("UPDATE location_history SET device_id = ? WHERE device_name = ? "
              "AND (device_id LIKE '__:__:__:__:__:__' OR device_id = 'unavailable')");
    q.addBindValue(deviceId);
    q.addBindValue(deviceName);
    if (!q.exec()) {
        qWarning() << "adoptLegacyRecords failed:" << q.lastError().text();
        return;
    }
    m_adoptedIds.insert(deviceId);
    if (q.numRowsAffected() <= 0) return;

    m_knownDevices.clear();
    m_deviceIndices.clear();
    loadKnownDevices();
}

void LocationHistory::search(const QString &deviceId, int rangeIndex) {
    const QDate today = QDate::currentDate();
    QDateTime from, to = QDateTime::currentDateTime();

    switch (rangeIndex) {
    case 0: from = today.startOfDay(); break;
    case 1: from = today.addDays(-1).startOfDay();
            to = today.startOfDay().addSecs(-1); break;
    case 2: from = today.addDays(1 - today.dayOfWeek()).startOfDay(); break;
    default: from = QDateTime::fromSecsSinceEpoch(0); break;
    }

    QSqlQuery q(m_db);
    q.prepare(R"(
        SELECT device_name, room, timestamp
        FROM location_history
        WHERE device_id = ?
          AND timestamp >= ? AND timestamp <= ?
        ORDER BY timestamp DESC
        LIMIT 500
    )");
    q.addBindValue(deviceId);
    q.addBindValue(from.toSecsSinceEpoch());
    q.addBindValue(to.toSecsSinceEpoch());
    q.exec();

    QList<HistoryRecord> records;
    while (q.next()) {
        records.append({
            q.value(0).toString(),
            q.value(1).toString(),
            QDateTime::fromSecsSinceEpoch(q.value(2).toLongLong()),
        });
    }
    m_results.setRecords(records);
    m_resultCount = records.size();
    emit resultCountChanged();
}
