#pragma once
#include <QStringList>

// Java sends address, device name, RSSI and Base64 data. Only the name can span lines.
inline QStringList androidScanFields(const QString &entry) {
    const auto fields = entry.split('\n');
    if (fields.size() <= 4) return fields;
    return {fields.first(), fields.mid(1, fields.size() - 3).join('\n'),
            fields.at(fields.size() - 2), fields.last()};
}
