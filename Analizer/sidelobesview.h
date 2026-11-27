#ifndef SIDELOBESVIEW_H
#define SIDELOBESVIEW_H

#include "ilafile.h"
#include "mapwidget.h"
#include "channel.h"
#include <QWidget>

namespace Ui {
class SidelobesView;
}

class SidelobesView : public QWidget
{
    Q_OBJECT

public:
    explicit SidelobesView(Channel *c, QWidget *parent = nullptr);
    ~SidelobesView();
    void setMapWidget(int index);
    void setChartWidget(int index);
    void setChecked(int index);

signals:
    void save(QString,QString);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void on_prevButton_clicked();
    void on_nextButton_clicked();
    void on_okButton_clicked(bool checked);
    void on_noButton_clicked(bool checked);
    void on_saveButton_clicked();

private:
    Ui::SidelobesView *ui;
    QList<ILAFile *> files;
    Channel *ch;
    ChartView* chartView1;
    MapWidget *mapWidget;
    double map[64][MAX_SAMPLES];
    int index;
    bool saved;
    bool confirmClose();

};

#endif // SIDELOBESVIEW_H
