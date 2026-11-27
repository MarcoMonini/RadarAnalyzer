#ifndef FILEVIEW_H
#define FILEVIEW_H

#include "ilafile.h"
#include "mapwidget.h"
#include <QWidget>

namespace Ui {
class FileView;
}

class FileView : public QWidget
{
    Q_OBJECT

public:
    explicit FileView(ILAFile *ila, QString dir="", QWidget *parent = nullptr);
    ~FileView();

private slots:
    void on_triggerSpinBox_valueChanged(int arg1);
    //void on_normCheckBox_stateChanged(int arg1);

private:
    Ui::FileView *ui;
    ILAFile *file;
    QString directory;
    ChartView* chartView1;
    ChartView* chartView2;
    ChartView* chartView3;
    ChartView* chartView4;
    MapWidget *mapWidget;
    double map[64][MAX_SAMPLES];

};

#endif // FILEVIEW_H
