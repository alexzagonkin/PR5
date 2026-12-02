// fleetregistry.h
#ifndef FLEETREGISTRY_H
#define FLEETREGISTRY_H

#include <QObject>
#include <QMap>
#include <QElapsedTimer>
#include <QDateTime>

struct VehicleState {
    QElapsedTimer lastSeen;
    double lat = 0.0, lon = 0.0, alt = 0.0;
    QString status = "Online";
    int packets = 0;
};

class FleetRegistry : public QObject
{
    Q_OBJECT
public:
    explicit FleetRegistry(QObject *parent = nullptr);
    QMap<QString, VehicleState> getFleet() const { return m_fleet; }

public slots:
    void onTelemetry(quint8 sysid, quint8 compid, double lat, double lon, double alt);
    void checkTimeouts();

signals:
    void fleetChanged();
    void vehicleLost(quint8 sysid, quint8 compid);

private:
    QMap<QString, VehicleState> m_fleet; // Ключ "sysid:compid"
};

#endif
