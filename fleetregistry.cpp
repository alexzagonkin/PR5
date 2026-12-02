// fleetregistry.cpp
#include "fleetregistry.h"
#include <QDebug>

FleetRegistry::FleetRegistry(QObject *parent) : QObject(parent) {}

void FleetRegistry::onTelemetry(quint8 sysid, quint8 compid, double lat, double lon, double alt)
{
    QString key = QString("%1:%2").arg(sysid).arg(compid);
    if (!m_fleet.contains(key)) {
        m_fleet[key].lastSeen.start();
    }
    m_fleet[key].lat = lat;
    m_fleet[key].lon = lon;
    m_fleet[key].alt = alt;
    m_fleet[key].status = "Online";
    m_fleet[key].packets++;

    // Перезапускаем таймер только если он не активен, либо просто обновляем время
    if (m_fleet[key].lastSeen.elapsed() > 100) {
        m_fleet[key].lastSeen.restart();
    }
    emit fleetChanged();
}

void FleetRegistry::checkTimeouts()
{
    bool changed = false;
    for (auto it = m_fleet.begin(); it != m_fleet.end(); ++it) {
        if (it->status == "Online" && it->lastSeen.elapsed() > 3000) {
            it->status = "Offline";
            changed = true;
            // Вытаскиваем sysid и compid из ключа
            QStringList parts = it.key().split(":");
            emit vehicleLost(parts[0].toUInt(), parts[1].toUInt());
        }
    }
    if (changed) emit fleetChanged();
}
