// mavlinkmanager.h
#ifndef MAVLINKMANAGER_H
#define MAVLINKMANAGER_H

#include <QObject>
#include <QUdpSocket>

class MavlinkManager : public QObject
{
    Q_OBJECT
public:
    explicit MavlinkManager(QObject *parent = nullptr);
    bool start(quint16 port);

signals:
    void rawTelemetryReceived(quint8 sysid, quint8 compid, double lat, double lon, double rawAlt, double trueAlt, quint8 seq);
    void errorOccurred(const QString &msg);

private slots:
    void onReadyRead();

private:
    QUdpSocket *m_socket;
    QMap<QString, qint64> m_lastSeqs;
};

#endif
