#ifndef MAVLINKPARSER_H
#define MAVLINKPARSER_H

#include <QByteArray>
#include <cstdint>

// Структура пакета
#pragma pack(push, 1)
struct SimpleTelemetry {
    quint32 timestampMs;
    qint32  latitudeE7;
    qint32  longitudeE7;
    qint32  altitudeMm;
    qint32  trueAltitudeMm; // Для варианта 3 (истинная высота)
    quint16 flightMode;
    quint8  systemId;
    quint8  componentId;    // Для Варианта 3 задания 2
    quint8  seq;
};
#pragma pack(pop)

#endif // MAVLINKPARSER_H
