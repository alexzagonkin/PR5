#ifndef CUSTOMCHART_H
#define CUSTOMCHART_H

#include <QWidget>
#include <QVector>
#include <QColor>

class CustomChart : public QWidget
{
    Q_OBJECT
public:
    explicit CustomChart(QWidget *parent = nullptr);
    void appendData(double raw, double filtered);
    void clearData();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct DataPoint {
        double raw;
        double filtered;
    };
    QVector<DataPoint> m_data;
    const int MAX_POINTS = 300;

    // ПОМЕНЯЛИ ЦВЕТА МЕСТАМИ
    QColor m_colorRaw = QColor("#4ec9b0");      // Зеленый (Сырая)
    QColor m_colorFiltered = QColor("#f48771"); // Красный (Фильтр)

    QColor m_colorBg = QColor("#252526");
    QColor m_colorGrid = QColor("#3c3c3c");
    QColor m_colorText = QColor("#d4d4d4");
};

#endif
