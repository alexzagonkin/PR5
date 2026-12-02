#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QListWidget>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

#include "customchart.h"
#include "mavlinkmanager.h"
#include "fleetregistry.h"
#include "flightlogger.h"
#include "uavsimulator.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onRawTelemetry(quint8 sysid, quint8 compid, double lat, double lon, double rawAlt, double trueAlt, quint8 seq);
    void onFleetChanged();
    void onLogAdded();
    void onVehicleLost(quint8 sysid, quint8 compid);
    void onFilterComboChanged(int index);
    void onSaveLogClicked();
    void onSim1Clicked();
    void onSim2Clicked();

private:
    void setupUi();
    void updateChart(double raw, double filtered, double trueAlt);
    void updateMetricsTable();

    MavlinkManager *m_network;
    FleetRegistry *m_registry;
    FlightLogger *m_logger;
    UavSimulator *m_sim1;
    UavSimulator *m_sim2;

    // UI Элементы
    CustomChart *m_chartView;
    QTableWidget *m_metricsTable;
    QTableWidget *m_table;
    QListWidget *m_logList;
    QComboBox *m_comboFilter;
    QComboBox *m_comboActiveDrone;
    QComboBox *m_comboLogFilter;
    QPushButton *m_btnSaveLog;
    QPushButton *m_btnSim1;
    QPushButton *m_btnSim2;

    double m_alpha = 0.2;

    struct FilterState {
        double expEstimate = 0.0;
        double kalmanEstimate = 0.0;
        double kalmanCovariance = 1.0;

        double sumSqErrRaw = 0.0;
        double sumSqErrExp = 0.0;
        double sumSqErrKalman = 0.0;
        int count = 0;

        double lastAltitude = -1.0; // Для детекта резких скачков
    };
    QMap<QString, FilterState> m_filterStates;

    double m_processVar = 0.01;
    double m_measVar = 1.0;

    QTimer *m_timeoutTimer;
};

#endif
