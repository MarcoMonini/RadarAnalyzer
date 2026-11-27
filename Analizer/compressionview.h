#ifndef COMPRESSIONVIEW_H
#define COMPRESSIONVIEW_H

#include "ilafile.h"
#include "mapwidget.h"
#include <QWidget>

namespace Ui {
class CompressionView;
}

class CompressionView : public QWidget
{
    Q_OBJECT

public:
    explicit CompressionView(ILAFile *ila, QWidget *parent = nullptr, bool save = false);
    ~CompressionView();
    void saveScreenshot();

private slots:
    void on_triggerSpinBox_valueChanged(int arg1);

    void on_distanceSpinBox_valueChanged(int arg1);

private:
    Ui::CompressionView *ui;
    ILAFile *file;
    ChartView* chartView1;
    ChartView* chartView2;
    ChartView* chartView3;
    ChartView* chartView4;
    MapWidget *mapWidget;
    double map[64][MAX_SAMPLES];

};

#endif // COMPRESSIONVIEW_H
