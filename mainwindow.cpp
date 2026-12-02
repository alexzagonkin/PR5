#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QGroupBox>
#include <QHeaderView>
#include <QFileDialog>
#include <QMessageBox>
#include <QDateTime>
#include <QtMath>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("НСУ Практика 5 - Мега Мониторинг (Все варианты)");
    resize(1400, 800);

    setStyleSheet(R"(
        QMainWindow, QWidget { background-color: #1e1e1e; color: #d4d4d4; font-family: 'Segoe UI', sans-serif; }
        QGroupBox { border: 1px solid #3c3c3c; border-radius: 6px; margin-top: 10px; font-weight: bold; color: #569cd6; }
        QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top center; padding: 0 5px; }
        QPushButton { background-color: #0e639c; color: white; border: none; padding: 6px 12px; border-radius: 4px; font-weight: bold; }
        QPushButton:hover { background-color: #1177bb; }
        QPushButton:disabled { background-color: #3c3c3c; color: #888; }
        QComboBox { background-color: #252526; border: 1px solid #3c3c3c; padding: 4px; border-radius: 4px; }
        QTableWidget { background-color: #252526; alternate-background-color: #2d2d30; border: 1px solid #3c3c3c; gridline-color: #3c3c3c; }
        QHeaderView::section { background-color: #333333; color: #4ec9b0; padding: 4px; border: 1px solid #3c3c3c; }
        QListWidget { background-color: #252526; border: 1px solid #3c3c3c; }
        QLabel { font-family: 'Consolas', monospace; }
    )");

    m_network = new MavlinkManager(this);
    m_registry = new FleetRegistry(this);
    m_logger = new FlightLogger(this);

    m_sim1 = new UavSimulator(1, 1, 14540, this);
    m_sim2 = new UavSimulator(2, 2, 14540, this);

    setupUi();

    connect(m_network, &MavlinkManager::rawTelemetryReceived, this, &MainWindow::onRawTelemetry);
    connect(m_network, &MavlinkManager::errorOccurred, this, [this](const QString &err){
        m_logger->logEvent(0, "warning", err);
    });

    connect(m_registry, &FleetRegistry::fleetChanged, this, &MainWindow::onFleetChanged);
    connect(m_registry, &FleetRegistry::vehicleLost, this, &MainWindow::onVehicleLost);
    connect(m_logger, &FlightLogger::recordAdded, this, &MainWindow::onLogAdded);

    if (m_network->start(14540)) {
        m_logger->logEvent(0, "info", "НСУ запущена. Порт 14540 открыт.");
    }

    m_timeoutTimer = new QTimer(this);
    connect(m_timeoutTimer, &QTimer::timeout, m_registry, &FleetRegistry::checkTimeouts);
    m_timeoutTimer->start(1000);
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi()
{
    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(5, 5, 5, 5);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);

    // ================= ЛЕВАЯ ПАНЕЛЬ =================
    QWidget *leftWidget = new QWidget;
    QVBoxLayout *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0, 0, 5, 0);

    QHBoxLayout *topCtrls = new QHBoxLayout;
    m_btnSim1 = new QPushButton("Запустить Эмулятор 1");
    m_btnSim2 = new QPushButton("Запустить Эмулятор 2");

    m_comboActiveDrone = new QComboBox;
    m_comboActiveDrone->addItem("1:1", "1:1");
    m_comboActiveDrone->addItem("2:2", "2:2");
    m_comboActiveDrone->setFixedWidth(80);

    m_comboFilter = new QComboBox;
    m_comboFilter->addItems({"Без фильтра", "Экспоненциальный", "Фильтр Калмана"});
    m_comboFilter->setFixedWidth(180);

    topCtrls->addWidget(m_btnSim1);
    topCtrls->addWidget(m_btnSim2);
    topCtrls->addSpacing(10);
    topCtrls->addWidget(new QLabel("Дрон:"));
    topCtrls->addWidget(m_comboActiveDrone);
    topCtrls->addSpacing(10);
    topCtrls->addWidget(new QLabel("Фильтр:"));
    topCtrls->addWidget(m_comboFilter);
    topCtrls->addStretch();
    leftLayout->addLayout(topCtrls);

    m_chartView = new CustomChart(this);
    leftLayout->addWidget(m_chartView, 1);

    // ТАБЛИЦА СКО
    m_metricsTable = new QTableWidget(4, 3, this);
    m_metricsTable->setHorizontalHeaderLabels({"Алгоритм", "СКО (м)", "Ошибка (%)"});
    m_metricsTable->verticalHeader()->setVisible(false);
    m_metricsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_metricsTable->setFixedHeight(140);
    m_metricsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_metricsTable->setSelectionMode(QAbstractItemView::NoSelection);

    m_metricsTable->setItem(0, 0, new QTableWidgetItem("Сырая телеметрия"));
    m_metricsTable->setItem(1, 0, new QTableWidgetItem("Экспоненциальный фильтр"));
    m_metricsTable->setItem(2, 0, new QTableWidgetItem("Фильтр Калмана"));

    leftLayout->addWidget(m_metricsTable);

    // ================= ПРАВАЯ ПАНЕЛЬ =================
    QWidget *rightWidget = new QWidget;
    QVBoxLayout *rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox *gbTable = new QGroupBox("Мониторинг парка (SysID:CompID)");
    QVBoxLayout *layTable = new QVBoxLayout(gbTable);
    m_table = new QTableWidget(0, 5);
    m_table->setHorizontalHeaderLabels({"Аппарат", "Статус", "Высота", "Пакетов", "Последний"});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setAlternatingRowColors(true);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layTable->addWidget(m_table);
    rightLayout->addWidget(gbTable);

    QGroupBox *gbLog = new QGroupBox("Журнал событий");
    QVBoxLayout *layLog = new QVBoxLayout(gbLog);

    QHBoxLayout *logCtrls = new QHBoxLayout;
    m_comboLogFilter = new QComboBox;
    m_comboLogFilter->addItems({"Все", "Только Critical", "Без Info"});
    m_btnSaveLog = new QPushButton("Экспорт CSV");
    logCtrls->addWidget(new QLabel("Фильтр:"));
    logCtrls->addWidget(m_comboLogFilter);
    logCtrls->addStretch();
    logCtrls->addWidget(m_btnSaveLog);

    m_logList = new QListWidget;
    layLog->addLayout(logCtrls);
    layLog->addWidget(m_logList);
    rightLayout->addWidget(gbLog);

    splitter->addWidget(leftWidget);
    splitter->addWidget(rightWidget);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);

    mainLayout->addWidget(splitter);
    setCentralWidget(central);

    connect(m_btnSim1, &QPushButton::clicked, this, &MainWindow::onSim1Clicked);
    connect(m_btnSim2, &QPushButton::clicked, this, &MainWindow::onSim2Clicked);
    connect(m_comboFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterComboChanged);
    connect(m_comboLogFilter, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onLogAdded);
    connect(m_btnSaveLog, &QPushButton::clicked, this, &MainWindow::onSaveLogClicked);

    connect(m_comboActiveDrone, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int){
        m_chartView->clearData();
        updateMetricsTable();
        m_logger->logEvent(0, "info", "Оператор переключил график на дрон " + m_comboActiveDrone->currentText());
    });
}

void MainWindow::onSim1Clicked() { m_sim1->start(); m_btnSim1->setEnabled(false); }
void MainWindow::onSim2Clicked() { m_sim2->start(); m_btnSim2->setEnabled(false); }

void MainWindow::onRawTelemetry(quint8 sysid, quint8 compid, double lat, double lon, double rawAlt, double trueAlt, quint8 seq)
{
    Q_UNUSED(seq);
    m_registry->onTelemetry(sysid, compid, lat, lon, rawAlt);

    QString droneKey = QString("%1:%2").arg(sysid).arg(compid);

    if (!m_filterStates.contains(droneKey)) {
        FilterState st;
        st.expEstimate = rawAlt;
        st.kalmanEstimate = rawAlt;
        st.lastAltitude = rawAlt;
        m_filterStates[droneKey] = st;

        if (sysid == 1 && compid == 1) {
            m_logger->logEvent(sysid, "info", "Аппарат 1:1 появился в сети");
        } else if (sysid == 2 && compid == 2) {
            m_logger->logEvent(sysid, "info", "Аппарат 2:2 появился в сети");
        }
    }

    FilterState &state = m_filterStates[droneKey];

    // ЛОГИКА РЕЗКОГО СНИЖЕНИЯ (больше 5 метров за тик)
    if (state.lastAltitude >= 0.0) {
        double delta = rawAlt - state.lastAltitude;
        if (delta < -5.0) {
            m_logger->logEvent(sysid, "warning",
                               QString("Резкое снижение! Дельта: %1 м").arg(delta, 0, 'f', 1));
        }
    }
    state.lastAltitude = rawAlt;

    state.expEstimate = m_alpha * rawAlt + (1.0 - m_alpha) * state.expEstimate;

    state.kalmanCovariance += m_processVar;
    double k = state.kalmanCovariance / (state.kalmanCovariance + m_measVar);
    state.kalmanEstimate += k * (rawAlt - state.kalmanEstimate);
    state.kalmanCovariance *= (1.0 - k);

    state.sumSqErrRaw += qPow(rawAlt - trueAlt, 2);
    state.sumSqErrExp += qPow(state.expEstimate - trueAlt, 2);
    state.sumSqErrKalman += qPow(state.kalmanEstimate - trueAlt, 2);
    state.count++;

    if (droneKey == m_comboActiveDrone->currentData().toString()) {

        double filteredAlt = rawAlt;
        int idx = m_comboFilter->currentIndex();
        if (idx == 1) filteredAlt = state.expEstimate;
        if (idx == 2) filteredAlt = state.kalmanEstimate;

        if (state.count % 10 == 0) {
            updateMetricsTable();
        }

        updateChart(rawAlt, filteredAlt, trueAlt);
    }
}

void MainWindow::updateMetricsTable()
{
    QString droneKey = m_comboActiveDrone->currentData().toString();
    if (!m_filterStates.contains(droneKey)) return;

    FilterState &state = m_filterStates[droneKey];
    if (state.count == 0) return;

    double rmseRaw = qSqrt(state.sumSqErrRaw / state.count);
    double rmseExp = qSqrt(state.sumSqErrExp / state.count);
    double rmseKalman = qSqrt(state.sumSqErrKalman / state.count);

    auto setMetric = [&](int row, double val) {
        QTableWidgetItem *item = new QTableWidgetItem(QString::number(val, 'f', 2));
        item->setTextAlignment(Qt::AlignCenter);
        item->setForeground(QBrush(QColor("#4ec9b0")));
        m_metricsTable->setItem(row, 1, item);

        QTableWidgetItem *itemPct = new QTableWidgetItem(QString::number((val / 100.0) * 100.0, 'f', 1) + "%");
        itemPct->setTextAlignment(Qt::AlignCenter);
        itemPct->setForeground(QBrush(QColor("#dcdcaa")));
        m_metricsTable->setItem(row, 2, itemPct);
    };

    setMetric(0, rmseRaw);
    setMetric(1, rmseExp);
    setMetric(2, rmseKalman);
}

void MainWindow::updateChart(double raw, double filtered, double trueAlt)
{
    Q_UNUSED(trueAlt);
    m_chartView->appendData(raw, filtered);
}

void MainWindow::onFilterComboChanged(int index) {
    m_logger->logEvent(0, "info", "Смена фильтра на: " + m_comboFilter->currentText());
}

void MainWindow::onFleetChanged()
{
    auto fleet = m_registry->getFleet();
    m_table->setRowCount(0);

    for (auto it = fleet.begin(); it != fleet.end(); ++it) {
        int row = m_table->rowCount();
        m_table->insertRow(row);

        m_table->setItem(row, 0, new QTableWidgetItem(it.key()));

        QTableWidgetItem *statusItem = new QTableWidgetItem(it->status);
        if (it->status == "Offline") statusItem->setForeground(QBrush(QColor("#f48771")));
        else statusItem->setForeground(QBrush(QColor("#4ec9b0")));
        m_table->setItem(row, 1, statusItem);

        m_table->setItem(row, 2, new QTableWidgetItem(QString::number(it->alt, 'f', 1) + " м"));
        m_table->setItem(row, 3, new QTableWidgetItem(QString::number(it->packets)));

        QString timeStr = it->lastSeen.isValid() ?
                              QString::number(it->lastSeen.elapsed() / 1000.0, 'f', 1) + " с назад" : "N/A";
        m_table->setItem(row, 4, new QTableWidgetItem(timeStr));
    }
}

void MainWindow::onVehicleLost(quint8 sysid, quint8 compid)
{
    m_logger->logEvent(sysid, "critical", QString("Потеря связи с аппаратом %1:%2").arg(sysid).arg(compid));
}

void MainWindow::onLogAdded()
{
    auto records = m_logger->records();
    m_logList->clear();
    int filterMode = m_comboLogFilter->currentIndex();

    for (const auto &rec : records) {
        if (filterMode == 1 && rec.severity != "critical") continue;
        if (filterMode == 2 && rec.severity == "info") continue;

        QString timeStr = rec.timestamp.toString("HH:mm:ss");
        QString txt = QString("[%1] [%2] SysID:%3 | %4").arg(timeStr).arg(rec.severity.toUpper()).arg(rec.sysid).arg(rec.message);

        QListWidgetItem *item = new QListWidgetItem(txt);
        if (rec.severity == "critical") item->setForeground(QBrush(QColor("#f48771")));
        else if (rec.severity == "warning") item->setForeground(QBrush(QColor("#dcdcaa")));
        else item->setForeground(QBrush(QColor("#9cdcfe")));
        m_logList->addItem(item);
    }
    m_logList->scrollToBottom();
}

void MainWindow::onSaveLogClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить журнал", "telemetry_log.csv", "CSV Files (*.csv)");
    if (!fileName.isEmpty()) {
        m_logger->saveToFile(fileName);
        QMessageBox::information(this, "Успех", "Журнал успешно сохранен!");
    }
}
