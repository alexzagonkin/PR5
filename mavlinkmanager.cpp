// mavlinkmanager.cpp
#include "mavlinkmanager.h"
#include "mavlinkparser.h"
#include <QNetworkDatagram>
#include <cstring>

MavlinkManager::MavlinkManager(QObject *parent) : QObject(parent) {
    m_socket = new QUdpSocket(this);
}

bool MavlinkManager::start(quint16 port) {
    if (!m_socket->bind(QHostAddress::AnyIPv4, port)) {
        emit errorOccurred("Не удалось занять порт " + QString::number(port));
        return false;
    }
    connect(m_socket, &QUdpSocket::readyRead, this, &MavlinkManager::onReadyRead);
    return true;
}

void MavlinkManager::onReadyRead() {
    while (m_socket->hasPendingDatagrams()) {
        QNetworkDatagram dg = m_socket->receiveDatagram();
        if (dg.data().size() == sizeof(SimpleTelemetry)) {
            SimpleTelemetry t;
            memcpy(&t, dg.data().constData(), sizeof(t));

            // Потери по seq (Вариант 2 задания 2)
            QString key = QString("%1:%2").arg(t.systemId).arg(t.componentId);
            if (m_lastSeqs.contains(key)) {
                qint64 expected = (m_lastSeqs[key] + 1) % 256;
                if (t.seq != expected) {
                    qint64 lost = (t.seq - expected + 256) % 256;
                    if (lost > 0 && lost < 100) {
                        emit errorOccurred(QString("Потеря пакетов SysID %1: %2").arg(t.systemId).arg(lost));
                    }
                }
            }
            m_lastSeqs[key] = t.seq;

            double lat = t.latitudeE7 / 1e7;
            double lon = t.longitudeE7 / 1e7;
            double alt = t.altitudeMm / 1000.0;
            double trueAlt = t.trueAltitudeMm / 1000.0;

            emit rawTelemetryReceived(t.systemId, t.componentId, lat, lon, alt, trueAlt, t.seq);
        }
    }
}
