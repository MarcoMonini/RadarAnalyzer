#include "chartview.h"
#include <QDebug>
#include <QLineSeries>
#include <QSplineSeries>

ChartView::ChartView(Chart *chart, QWidget *parent) : QtCharts::QChartView(chart, parent)
{
    graph = chart;
    graph->setParent(this);

    x_=y_=width_=heigth_=0;
    move = false; stop = false;
    zoomarea = nullptr;
    _center.setX(0);
    _center.setY(0);

}

ChartView::~ChartView()
{
    graph->removeAllSeries();
}

void ChartView::mousePressEvent(QMouseEvent *event)
{
    //qDebug() << "mousePressEvent" << event->pos().x() << event->pos().y() << event->button();

    if(event->button()==Qt::RightButton){
        move = true;
        _last_mouse_pos = event->pos();
        return;
    }else{
        move = false;
    }

    x_ = event->pos().x();
    y_ = event->pos().y();
}

void ChartView::mouseMoveEvent(QMouseEvent * event)
{
    //qDebug() << "ChartView::mouseMoveEvent";
    _mouse_pos = event->pos();
    if(move){
        int dx = event->pos().x() - _last_mouse_pos.x();
        int dy = event->pos().y() - _last_mouse_pos.y();
        _last_mouse_pos = event->pos();
        if(!chart()->isZoomed()){
            _center.setX(_center.x()+dx);
            _center.setY(_center.y()-dy);
        }
        chart()->scroll(-dx, dy);
        return;
    }

    if(x_!=0 || y_!=0){

        int w=0; int h=0; int s=0; int e=0;

        if(event->pos().x()>x_){
            s = x_;
            w = event->pos().x() - x_;
        }else{
            s = event->pos().x();
            w = x_ - event->pos().x();
        }
        if(event->pos().y()>y_){
            e = y_;
            h = event->pos().y() - y_;
        }else{
            e = event->pos().y();
            h = y_ - event->pos().y();
        }

        zoomarea = new QRectF(s,e,w,h);

    }

    viewport()->update();

}

void ChartView::mouseReleaseEvent(QMouseEvent *event)
{
    //qDebug() << "mouseReleaseEvent" << event->pos().x() << event->pos().y();

    if(move || stop){
        move = false;
        stop = false;
        return;
    }

    if(event->pos().x()>x_){
        width_ = event->pos().x() - x_;
    }else{
        width_ = x_ - event->pos().x();
        x_ = event->pos().x();
    }
    if(event->pos().y()>y_){
        heigth_ = event->pos().y() - y_;
    }else{
        heigth_ = y_ - event->pos().y();
        y_ = event->pos().y();
    }

    if (width_!=0 && heigth_ !=0){
        QRectF *rect = new QRectF(x_,y_,width_,heigth_);
        chart()->zoomIn(*rect);
    }

    x_=y_=width_=heigth_=0;
    if(zoomarea!=nullptr){
        zoomarea->setX(0);
        zoomarea->setY(0);
        zoomarea->setWidth(0);
        zoomarea->setHeight(0);
    }
    viewport()->update();
}

void ChartView::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Plus:
        chart()->zoomIn();
        break;
    case Qt::Key_Minus:
        chart()->zoomOut();
        break;
    }
}

void ChartView::paintEvent(QPaintEvent *event)
{
    QtCharts::QChartView::paintEvent(event);
    QPainter pnt(viewport());
    if (x_!=0 && y_!=0 && zoomarea!=nullptr){
        pnt.fillRect(*zoomarea,QColor(100,255,120,120));
    }

    if(_mouse_pos.x() > graph->plotArea().left() && _mouse_pos.y() > graph->plotArea().top()
       && _mouse_pos.x() < graph->plotArea().left() + graph->plotArea().width()
       && _mouse_pos.y() < graph->plotArea().top() + graph->plotArea().height() ){

        QPointF valueP = graph->mapToValue(_mouse_pos);
        //QRect rect(_mouse_pos.x(), _mouse_pos.y(), 150, 150);
        QString asseX = (graph->axisX()->titleText().length()>0) ? graph->axisX()->titleText() : "X";
        QString asseY = (graph->axisY()->titleText().length()>0) ? graph->axisY()->titleText() : "Y";
        QString text1 = asseX+": " + QString::number(valueP.x(),'f',3);
        QString text2 = asseY+": " + QString::number(valueP.y(),'f',3);
        QString m_text = text1 + "\n" + text2;
        QFont m_font;
        QFontMetrics metrics(m_font);
        QRect m_textRect = metrics.boundingRect(QRect(_mouse_pos.x(), _mouse_pos.y(), 150, 150), Qt::AlignLeft, m_text);
        int d = 20;
        m_textRect.translate(d, d);
        QRect m_rect = m_textRect.adjusted(-(d/4), -(d/4), (d/4), (d/4));
        pnt.drawLine(_mouse_pos.x(),_mouse_pos.y(),_mouse_pos.x()+((d*2)),_mouse_pos.y()+d-(d/4));
        pnt.drawLine(_mouse_pos.x(),_mouse_pos.y(),_mouse_pos.x()+d-(d/4),_mouse_pos.y()+((d*2)));
        pnt.drawRect(m_rect);
        pnt.drawText(m_textRect, Qt::AlignLeft, m_text);
    }


}

void ChartView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if(event->button()==Qt::LeftButton){
        chart()->zoomReset();
        chart()->scroll(_center.x(),_center.y());
        _center.setX(0);
        _center.setY(0);

    }else if(event->button()==Qt::RightButton){
        chart()->zoomOut();
    }
    stop = true;
}
