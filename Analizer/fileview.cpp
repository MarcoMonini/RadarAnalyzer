#include "fileview.h"
#include "ui_fileview.h"

#include <QIcon>

FileView::FileView(ILAFile *ila, QString dir, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::FileView)
{
    if(PREVIEW){qDebug()<<"new FileView::FileView()";}

    directory = dir;
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    file = ila;
    chartView1 = nullptr; chartView2 = nullptr; chartView3=nullptr; chartView4=nullptr;

    if(file->triggers.length()==0){
        return;
    }

    for(int i=0;i<NUM_TRIGGER;i++){
        for(int j=0;j<MAX_SAMPLES;j++){
            if(i < file->length() && j < file->triggers[i]->M.length()){
                map[i][j] = file->triggers[i]->M[j];
            }else{
                map[i][j] = 0;
            }
        }
    }

    mapWidget = new MapWidget(this,map,file->triggers[0]->M.length(),-1,file->triggerX,file->noise/2);
    ui->layout1->addWidget(mapWidget);

    ChartView *view2;
    if(file->mainbang){
        view2 = file->ShowRT60();
    }else{
        view2 = file->ADCView();
    }
    ui->layout2->addWidget(view2);
    chartView2 = view2;

    ChartView *view3 = file->MAGView();
    ui->layout31->addWidget(view3);
    chartView3 = view3;

    ChartView *view4 = file->triggers[file->triggerX]->IQMChartView();
    ui->layout41->addWidget(view4);
    chartView4 = view4;

    double rpm = file->prf*file->span/(file->triggers.length()*6);
    ui->magLabel->setText("Lev: "+QString::number(invdb(file->level()),'f',0)+" ud");
    ui->noiseLabel->setText("Clutter: "+QString::number(file->noise/2,'f',1)+" dB");
    ui->snLabel->setText("S/N: "+QString::number(file->level() - file->noise,'f',1)+" dB");
    ui->biasLabel->setText("Bias: "+QString::number(file->bias,'f',0)+" ud");
    ui->spanLabel->setText("Span: "+QString::number(file->span,'f',3)+"°");
    //ui->centerLabel->setText("Center: "+QString::number(file->center,'f',0));
    ui->rpmLabel->setText("RPM: "+QString::number(rpm,'f',0));
    ui->offsetLabel->setText("Offset: "+QString::number(file->offset,'f',3)+"°");
    ui->prfLabel->setText("PRF: "+QString::number(file->prf,'f',0)+" Hz");
    ui->bw3Label->setText("BW-3dB: "+QString::number(file->bw3,'f',3)+"°");
    ui->bw6Label->setText("BW-6dB: "+QString::number(file->bw6,'f',3)+"°");
    ui->bw10Label->setText("BW-10dB: "+QString::number(file->bw10,'f',3)+"°");
    ui->bw20Label->setText("BW-20dB: "+QString::number(file->bw20,'f',3)+"°");

    ui->triggerSpinBox->setRange(0,file->triggers.length()-1);
    ui->triggerSpinBox->setValue(file->triggerX);
    ui->trgMagLabel->setText("MAG: "+QString::number(file->triggers[file->triggerX]->meanMag,'f',1)+" dBud");
    ui->trgNoiseLabel->setText("Clutter: "+QString::number(file->triggers[file->triggerX]->noise,'f',1)+" dBud");
    ui->trgSNLabel->setText("S/N: "+QString::number(file->triggers[file->triggerX]->meanMag - (file->triggers[file->triggerX]->noise),'f',1)+" dBud");

}

FileView::~FileView()
{
    if(PREVIEW){qDebug()<<"FileView::~FileView()";}
    delete chartView1; delete chartView2; delete chartView3; delete chartView4;delete mapWidget;
    delete ui;
}

void FileView::on_triggerSpinBox_valueChanged(int arg1)
{
    if(PREVIEW){qDebug()<<"FileView::on_triggerSpinBox_valueChanged(int arg1)";}
    ChartView *view = file->triggers[arg1]->IQMChartView();
    QLayoutItem *old = ui->layout41->replaceWidget(chartView4,view);
    old->invalidate();
    delete chartView4;
    chartView4 = view;
    chartView4->show();

    ui->trgMagLabel->setText("MAG: "+QString::number(file->triggers[arg1]->meanMag,'f',1)+" dBud");
    ui->trgNoiseLabel->setText("Clutter: "+QString::number(file->triggers[arg1]->noise,'f',1)+" dBud");
    ui->trgSNLabel->setText("S/N: "+QString::number(file->triggers[arg1]->meanMag - file->triggers[arg1]->noise,'f',1)+" dBud");

    MapWidget *mapW = new MapWidget(this,
                                    map,
                                    file->triggers[0]->M.length(),
                                    -1,
                                    arg1,
                                    file->noise/2);
    QLayoutItem *oldMap = ui->layout1->replaceWidget(mapWidget,mapW);
    oldMap->invalidate();
    delete mapWidget;
    mapWidget = mapW;

}
