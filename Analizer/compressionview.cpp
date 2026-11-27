#include "compressionview.h"
#include "ui_compressionview.h"

#include <QIcon>
#include <QTimer>

CompressionView::CompressionView(ILAFile *ila, QWidget *parent, bool save) :
    QWidget(parent),
    ui(new Ui::CompressionView)
{

    if(PREVIEW){qDebug()<<"new CompressionView::CompressionView()";}

    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    file = ila;
    chartView1 = nullptr; chartView2 = nullptr; chartView3=nullptr; chartView4=nullptr;

    if(file->length()){
        for(int i=0;i<NUM_TRIGGER;i++){
            for(int j=0;j<MAX_SAMPLES;j++){
                if(i < file->length() && j < file->triggers[i]->FFTM.length()){
                    map[i][j] = file->triggers[i]->FFTM[j];
                }else{
                    map[i][j] = 0;
                }
            }
        }

        mapWidget = new MapWidget(this, map,
                                  file->triggers[0]->FFTM.length(),
                                  file->triggers[file->triggerXFFT]->indexMaxFFT,
                                  file->triggerXFFT,
                                  file->noiseFFT/2);
        ui->layout1->addWidget(mapWidget);
        chartView2 = file->SlowFFTView(file->triggers[file->triggerXFFT]->indexMaxFFT);
        ui->layout21->addWidget(chartView2);
        chartView3 = file->triggers[file->triggerXFFT]->FastFFTView();
        ui->layout3->addWidget(chartView3);

        ui->distanceSpinBox->setMaximum(file->triggers[file->triggerXFFT]->FFTM.length());
        ui->distanceSpinBox->setValue(file->triggers[file->triggerXFFT]->indexMaxFFT);
        ui->magLabel->setText("MAG: "+QString::number(file->triggers[file->triggerXFFT]->maxFFT/2,'f',1)+" dB");
        ui->noiseLabel->setText("Clutter: "+QString::number(file->noiseFFT/2,'f',1)+" dB");
        ui->snLabel->setText("S/N: "+QString::number((file->triggers[file->triggerXFFT]->maxFFT/2) - (file->noiseFFT/2),'f',1)+" dB");
        ui->bw3Label->setText("BW-3dB: "+QString::number(file->bw3C,'f',3)+" °");
        ui->bw6Label->setText("BW-6dB: "+QString::number(file->bw6C,'f',3)+" °");
        ui->bw10Label->setText("BW-10dB: "+QString::number(file->bw10C,'f',3)+" °");
        ui->bw20Label->setText("BW-20dB: "+QString::number(file->bw20C,'f',3)+" °");

        ui->triggerSpinBox->setMaximum(file->triggers.length()-1);
        ui->triggerSpinBox->setValue(file->triggerXFFT);
        ui->fastMagLabel->setText("MAG: "+QString::number(file->triggers[file->triggerXFFT]->maxFFT/2,'f',1)+" dB");
        ui->fastNoiseLabel->setText("Clutter: "+QString::number(file->triggers[file->triggerXFFT]->noiseFFT/2,'f',1)+" dB");
        ui->fastSnLabel->setText("S/N: "+QString::number(file->triggers[file->triggerXFFT]->maxFFT/2 - file->triggers[file->triggerXFFT]->noiseFFT/2,'f',1)+" dB");
    }

    if(save){
         QTimer::singleShot(1200, this, &CompressionView::saveScreenshot);
    }

}

CompressionView::~CompressionView()
{
    if(PREVIEW){qDebug()<<"CompressionView::~CompressionView()";}
    delete mapWidget; delete ui;
}

void CompressionView::saveScreenshot()
{
    if(PREVIEW){qDebug()<<"new CompressionView::saveScreenshot()";}
    QString cartella = "";
    QList<QString> split = file->directory.split("/");
    for(int i = 0;i<split.length()-2;i++){
        cartella+=split[i]+"/";
    }
    CompressionView::grab().toImage().save(cartella+"echo.png");

    close();
}

void CompressionView::on_triggerSpinBox_valueChanged(int arg1)
{
    if(PREVIEW){qDebug()<<"new CompressionView::on_triggerSpinBox_valueChanged(int arg1)";}
    ChartView *view = file->triggers[arg1]->FastFFTView();
    QLayoutItem *old = ui->layout3->replaceWidget(chartView3,view);
    old->invalidate();
    delete chartView3;
    chartView3 = view;
    chartView3->show();
    mapWidget->setLines(ui->distanceSpinBox->value(),arg1);
    ui->fastMagLabel->setText("MAG: "+QString::number(file->triggers[arg1]->maxFFT/2,'f',1)+" dB");
    ui->fastNoiseLabel->setText("Clutter: "+QString::number(file->triggers[arg1]->noiseFFT/2,'f',1)+" dB");
    ui->fastSnLabel->setText("S/N: "+QString::number(file->triggers[arg1]->maxFFT/2 - file->triggers[arg1]->noiseFFT/2,'f',1)+" dB");
}

void CompressionView::on_distanceSpinBox_valueChanged(int arg1)
{
    if(PREVIEW){qDebug()<<"new CompressionView::on_distanceSpinBox_valueChanged(int arg1)";}
    ChartView *view = file->SlowFFTView(arg1);
    QLayoutItem *old = ui->layout21->replaceWidget(chartView2,view);
    old->invalidate();
    delete chartView2;
    chartView2 = view;
    chartView2->show();
    mapWidget->setLines(arg1, ui->triggerSpinBox->value());

}
