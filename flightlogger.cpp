// flightlogger.cpp
#include "flightlogger.h"
#include <QFile>
#include <QTextStream>

FlightLogger::FlightLogger(QObject *parent) : QObject(parent) {}

void FlightLogger::logEvent(quint8 sysid, const QString &severity, const QString &message)
{
    LogRecord rec;
    rec.timestamp = QDateTime::currentDateTime();
    rec.severity = severity;
    rec.sysid = sysid;
    rec.message = message;
    m_records.append(rec);
    emit recordAdded();
}

void FlightLogger::saveToFile(const QString &path) const
{
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << "Time;Severity;SysID;Message\n";
        for (const auto &rec : m_records) {
            out << rec.timestamp.toString("yyyy-MM-dd HH:mm:ss.zzz") << ";"
                << rec.severity << ";"
                << rec.sysid << ";"
                << rec.message << "\n";
        }
    }
}
