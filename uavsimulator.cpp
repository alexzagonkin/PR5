// uavsimulator.cpp
#include "uavsimulator.h"
#include "mavlinkparser.h"
#include <QDateTime>
#include <QRandomGenerator>
#include <QDebug>

UavSimulator::UavSimulator(quint8 sysid, quint8 compid, quint16 targetPort, QObject *parent)
    : QObject(parent), m_sysid(sysid), m_compid(compid), m_port(targetPort)
{
    m_socket = new QUdpSocket(this);
    m_timer = new QTimer(this);
    m_timer->setInterval(100); // 10 Гц
    connect(m_timer, &QTimer::timeout, this, &UavSimulator::sendTelemetry);
}

void UavSimulator::start() {
    m_timer->start();
    qDebug() << "Simulator started for SysID:" << m_sysid << "CompID:" << m_compid;
}

void UavSimulator::stop() { m_timer->stop(); }

void UavSimulator::sendTelemetry()
{
    m_trueAltitude += 0.5; // Плавный набор высоты
    if (m_trueAltitude > 100.0) m_trueAltitude = 0.0;
    m_drift += 0.001;

    SimpleTelemetry t;
    t.timestampMs = QDateTime::currentMSecsSinceEpoch() % 4294967295ULL;
    t.latitudeE7  = static_cast<qint32>(55.752220 * 1e7);
    t.longitudeE7 = static_cast<qint32>(37.615560 * 1e7);

    // Шум ±1.5 метра
    double noise = (QRandomGenerator::global()->generateDouble() - 0.5) * 3.0;
    t.altitudeMm = static_cast<qint32>((m_trueAltitude + noise) * 1000.0);
    t.trueAltitudeMm = static_cast<qint32>(m_trueAltitude * 1000.0); // Истинная для СКО

    t.flightMode = 4; // GUIDED
    t.systemId = m_sysid;
    t.componentId = m_compid;
    t.seq = m_seq++;

    QByteArray data(reinterpret_cast<const char*>(&t), sizeof(t));
    m_socket->writeDatagram(data, QHostAddress::LocalHost, m_port);
}
