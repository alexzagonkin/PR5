// uavsimulator.h
#ifndef UAVSIMULATOR_H
#define UAVSIMULATOR_H

#include <QObject>
#include <QUdpSocket>
#include <QTimer>

class UavSimulator : public QObject
{
    Q_OBJECT
public:
    explicit UavSimulator(quint8 sysid, quint8 compid, quint16 targetPort, QObject *parent = nullptr);
    void start();
    void stop();

private slots:
    void sendTelemetry();

private:
    QUdpSocket *m_socket;
    QTimer *m_timer;
    quint8 m_sysid;
    quint8 m_compid;
    quint16 m_port;
    quint8 m_seq = 0;
    double m_trueAltitude = 0.0;
    double m_drift = 0.0;
};

#endif
