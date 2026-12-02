#include "customchart.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <algorithm>

CustomChart::CustomChart(QWidget *parent) : QWidget(parent) {
    setMinimumSize(400, 300);
}

void CustomChart::appendData(double raw, double filtered) {
    m_data.append({raw, filtered});
    if (m_data.size() > MAX_POINTS) m_data.removeFirst();
    update();
}

void CustomChart::clearData() {
    m_data.clear();
    update();
}

void CustomChart::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), m_colorBg);

    int marginLeft = 40, marginRight = 15, marginTop = 25, marginBottom = 15;
    QRect plotArea = rect().adjusted(marginLeft, marginTop, -marginRight, -marginBottom);

    // Сетка
    painter.setPen(QPen(m_colorGrid, 1, Qt::DashLine));
    for (int i = 0; i <= 4; ++i) {
        int y = plotArea.top() + (plotArea.height() / 4) * i;
        painter.drawLine(plotArea.left(), y, plotArea.right(), y);
    }
    for (int i = 0; i <= 5; ++i) {
        int x = plotArea.left() + (plotArea.width() / 5) * i;
        painter.drawLine(x, plotArea.top(), x, plotArea.bottom());
    }

    // Легенда (цвета уже новые из m_colorRaw и m_colorFiltered)
    painter.setPen(m_colorRaw);
    painter.drawText(plotArea.left(), 15, "■ Сырая");
    painter.setPen(m_colorFiltered);
    painter.drawText(plotArea.left() + 60, 15, "■ Фильтр");

    if (m_data.isEmpty()) return;

    // Нормализация
    double minVal = 999999.0, maxVal = -999999.0;
    for (const auto &dp : m_data) {
        minVal = std::min({minVal, dp.raw, dp.filtered});
        maxVal = std::max({maxVal, dp.raw, dp.filtered});
    }
    double range = maxVal - minVal;
    if (range < 1.0) range = 1.0;
    minVal -= range * 0.1;
    maxVal += range * 0.1;

    // Ось Y
    painter.setPen(m_colorText);
    for (int i = 0; i <= 4; ++i) {
        double val = minVal + (maxVal - minVal) * (1.0 - (double)i / 4.0);
        int y = plotArea.top() + (plotArea.height() / 4) * i;
        painter.drawText(5, y + 5, QString::number(val, 'f', 1));
    }

    // Линии
    auto drawLine = [&](bool isRaw) {
        QPainterPath path;
        bool first = true;
        for (int i = 0; i < m_data.size(); ++i) {
            double val = isRaw ? m_data[i].raw : m_data[i].filtered;
            double xRatio = (double)i / (MAX_POINTS - 1);
            double yRatio = (val - minVal) / (maxVal - minVal);
            double px = plotArea.left() + xRatio * plotArea.width();
            double py = plotArea.bottom() - yRatio * plotArea.height();
            if (first) { path.moveTo(px, py); first = false; }
            else { path.lineTo(px, py); }
        }
        QPen pen(isRaw ? m_colorRaw : m_colorFiltered, isRaw ? 1.0 : 2.0);
        painter.setPen(pen);
        painter.drawPath(path);
    };
    drawLine(true);
    drawLine(false);
}
