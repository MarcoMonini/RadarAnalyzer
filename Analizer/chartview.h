#ifndef CHARTVIEW_H
#define CHARTVIEW_H

#include "chart.h"
#include "callout.h"
#include <QObject>
#include <QtCharts/QChartView>
#include <QtCharts/QChart>

class ChartView : public QtCharts::QChartView
{
    Q_OBJECT
public:
    ChartView(Chart *chart, QWidget *parent = nullptr);
    ~ChartView();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    int x_;
    int y_;
    int width_;
    int heigth_;
    QPointF _last_mouse_pos;
    QPointF _mouse_pos;
    bool move;
    bool stop;
    QPointF _center;
    QRectF *zoomarea;
    Chart *graph;

};

#endif // CHARTVIEW_H
