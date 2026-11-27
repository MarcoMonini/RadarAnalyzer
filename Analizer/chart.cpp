#include "chart.h"

#include <QAbstractSeries>
#include <QGraphicsSceneMouseEvent>
#include <QXYSeries>
#include <QDebug>

Chart::Chart(QGraphicsItem *parent, Qt::WindowFlags wFlags) : QtCharts::QChart(parent, wFlags)
{
    setAnimationOptions(QChart::SeriesAnimations);
}
