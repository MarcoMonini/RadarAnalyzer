#ifndef CHART_H
#define CHART_H

#include <QObject>
#include <QtCharts/QChart>
#include <QGestureEvent>

class Chart : public QtCharts::QChart
{
    Q_OBJECT
public:
    Chart(QGraphicsItem *parent = nullptr, Qt::WindowFlags wFlags = Qt::WindowFlags());

};

#endif // CHART_H
