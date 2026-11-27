#ifndef MAPWIDGET_H
#define MAPWIDGET_H

#include <QObject>
#include <QWidget>
#include <QPainter>

#define MAX_SAMPLES 131072
#define NUM_TRIGGER 64

class MapWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MapWidget(QWidget *parent = nullptr,
                       double valueMap[NUM_TRIGGER][MAX_SAMPLES] = {},
                       int length = 0,
                       int x = -1,
                       int y = -1,
                       double noise = 0);

public slots:
    void setPalette(int index);
    void setLines(int x, int y);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
     unsigned int actualPal[256];
     int maxLength;
     int actualLength = MAX_SAMPLES;
     unsigned char map[NUM_TRIGGER][MAX_SAMPLES];
     QImage mapImg;
     int line_x = 0;
     int line_y = 0;
     bool clicked = false;
     int start_cut_px = 0;
     int end_cut_px = 0;
     int start_cut_cella = 0;
     int end_cut_cella = 0;
     int length_celle = 0;

};

#endif // MAPWIDGET_H
