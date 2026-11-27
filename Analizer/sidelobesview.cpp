#include "sidelobesview.h"
#include "ui_sidelobesview.h"

#include <QIcon>
#include <QMessageBox>

SidelobesView::SidelobesView(Channel *c, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::SidelobesView)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);

    chartView1 = nullptr; mapWidget = nullptr;
    ch = c; index = 0; saved = true;
    for(int i=0; i< ch->files.length();i++){
        if(!ch->files[i]->corrupted){
            files.append(ch->files[i]);
        }
    }

    if(files.length()>0){
        setMapWidget(index);
        setChartWidget(index);
        setChecked(index);
    }else{
        this->destroy();
    }

}

SidelobesView::~SidelobesView()
{   
    delete ui;
}

void SidelobesView::setMapWidget(int idx)
{
    ILAFile *file = files[idx];

    for(int i=0;i<NUM_TRIGGER;i++){
        for(int j=0;j<MAX_SAMPLES;j++){
            if(i < file->length() && j < file->triggers[i]->FFTM.length()){
                map[i][j] = file->triggers[i]->FFTM[j];
            }else{
                map[i][j] = 0;
            }
        }
    }

    MapWidget * mapW = new MapWidget(this,map,file->triggers[0]->FFTM.length(),file->triggers[file->triggerXFFT]->indexMaxFFT,file->triggerXFFT,file->noiseFFT/2);
    if(mapWidget == nullptr){
        ui->layout2->addWidget(mapW);
    }else{
        QLayoutItem *old = ui->layout2->replaceWidget(mapWidget,mapW);
        old->invalidate();
        delete mapWidget;
    }
    mapWidget = mapW;
    mapWidget->show();

}

void SidelobesView::setChartWidget(int idx)
{
    ILAFile *file = files[idx];

    ChartView *view = file->SlowFFTView(file->triggers[file->triggerXFFT]->indexMaxFFT);
    if(chartView1 == nullptr){
        ui->layout1->addWidget(view);
    }else{
        QLayoutItem *old = ui->layout1->replaceWidget(chartView1,view);
        old->invalidate();
        delete chartView1;
    }
    chartView1 = view;
    chartView1->show();

}

void SidelobesView::setChecked(int idx)
{
    QString res = files[idx]->sidelobes;
    if(res=="ok"){
        ui->okButton->setChecked(true);
        ui->noButton->setChecked(false);
    }
    else if(res=="no"){
        ui->noButton->setChecked(true);
        ui->okButton->setChecked(false);
    }
    else{
        ui->okButton->setChecked(false);
        ui->noButton->setChecked(false);
    }
}

void SidelobesView::on_prevButton_clicked()
{
    if(index==0){
        return;
    }
    index = index-1;
    setMapWidget(index);
    setChartWidget(index);
    setChecked(index);
}

void SidelobesView::on_nextButton_clicked()
{
    if(index == files.length()-1){
        return;
    }
    index = index+1;
    setMapWidget(index);
    setChartWidget(index);
    setChecked(index);
}

void SidelobesView::on_okButton_clicked(bool checked)
{
    if(checked){
        if(ui->noButton->isChecked()){
            ui->noButton->setChecked(false);
        }
        files[index]->sidelobes = "ok";
        on_nextButton_clicked();
    }else{
        files[index]->sidelobes = "";
    }

    saved = false;
}

void SidelobesView::on_noButton_clicked(bool checked)
{
    if(checked){
        if(ui->okButton->isChecked()){
            ui->okButton->setChecked(false);
        }
        files[index]->sidelobes = "no";
        on_nextButton_clicked();
    }else{
        files[index]->sidelobes = "";
    }

    saved = false;
}

void SidelobesView::on_saveButton_clicked()
{
    ch->writeReport();
    saved = true;
    Q_EMIT(save(ch->directory,ch->checkSidelobes()));
    this->close();
}

void SidelobesView::closeEvent(QCloseEvent *event)
{
    if(saved || confirmClose()){
        event->accept();
    }else{
        event->ignore();
    }
}

bool SidelobesView::confirmClose()
{
    QMessageBox msgBox;
    msgBox.setText("Do you want to save your changes?");
    msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Save);
    int ret = msgBox.exec();
    switch (ret) {
    case QMessageBox::Save:
        ch->writeReport();
        Q_EMIT(save(ch->directory,ch->checkSidelobes()));
        return true;
    case QMessageBox::Cancel:
        return false;
    default:
        return false;
    }
}
