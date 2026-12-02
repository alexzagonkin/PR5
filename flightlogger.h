// flightlogger.h
#ifndef FLIGHTLOGGER_H
#define FLIGHTLOGGER_H

#include <QObject>
#include <QDateTime>
#include <QVector>

struct LogRecord {
    QDateTime timestamp;
    QString severity;
    quint8 sysid;
    QString message;
};

class FlightLogger : public QObject
{
    Q_OBJECT
public:
    explicit FlightLogger(QObject *parent = nullptr);
    QVector<LogRecord> records() const { return m_records; }
    void saveToFile(const QString &path) const;

public slots:
    void logEvent(quint8 sysid, const QString &severity, const QString &message);

signals:
    void recordAdded();

private:
    QVector<LogRecord> m_records;
};

#endif
