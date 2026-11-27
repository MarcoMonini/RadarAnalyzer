#include "chart.h"

#include "reportview.h"

#include "trigger.h"
#include "ui_reportview.h"
#include <math.h>
#include <QPrinter>
#include <QTextDocument>
#include <QTextFormat>
#include <QTextCursor>
#include <QDir>
#include <QLineSeries>
#include <QProcess>
#include <QValueAxis>
#include <QTimer>
#include <QInputDialog>

typedef struct {
    int frequency;
    QString result;
} freqres;

ReportView::ReportView(QList<ChannelReport*> summary,
                       QString dir,
                       //QString ser_guida,
                       QString mod_antenna,
                       //QString ope,
                       double ref,
                       double tol,
                       QString dtm,
                       QString trgt,
                       int mainbangRef,
                       QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ReportView)
{
    if(PREVIEW){qDebug()<<"new ReportView::ReportView()";}
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    summary = sortByFrequency(summary);
    canali = setInformations(summary);
    directory = dir;

    riferimento = ref;
    tolleranza = tol;
    desaturationRef = mainbangRef;
    datetime = dtm;
    squint = 0;

    info = readFromFile(directory+GUIDAFILE);
    info.bersaglio = trgt;
    info.modello = mod_antenna;

    if(canali.length()>2){
        double deltafreq = canali.last()->frequency - canali.first()->frequency;
        double deltaang = canali.last()->center - canali.first()->center;
        squint = deltaang*200/deltafreq;
    }

    ChartView *view1 = BW3View(canali);
    ui->layout1->addWidget(view1);
    chartView1 = view1;

    ChartView *view2 = MAGView(canali);
    ui->layout2->addWidget(view2);
    chartView2 = view2;

    ChartView *view3 = VSWRView(canali);
    ui->layout3->addWidget(view3);
    chartView3 = view3;

    ChartView *view4 = MainbangView(canali);
    ui->layout4->addWidget(view4);
    chartView4 = view4;

    if(info.modello.length()>3){
        bool ok = false;

        info.guida = QInputDialog::getText(this,"Guida d'onda","Inserisci il seriale della guida", QLineEdit::Normal,info.guida, &ok);
        if(ok)
            info.serialNumber = QInputDialog::getText(this,"S/N","Inserisci il seriale del sistema",QLineEdit::Normal,info.serialNumber, &ok);
        if(ok)
            info.partNumber = QInputDialog::getText(this,"P/N","Inserisci il part number dell'antenna",QLineEdit::Normal,info.partNumber, &ok);
        if(ok)
            info.operatore = QInputDialog::getText(this,"Operatore","Inserisci l'operatore che ha effettuato il test",QLineEdit::Normal,info.operatore, &ok);
        if(ok)
            info.modello = QInputDialog::getText(this,"Modello","Inserisci il modello dell'antenna",QLineEdit::Normal,info.modello, &ok);

        QStringList options = {"Guida fessurata", "Antenna completa"};
        int index = options.indexOf(info.tipologia);
        if(ok)
            info.tipologia = QInputDialog::getItem(this, "Tipologia", "Inserisci la tipologia del test", options, index, false, &ok);


        QStringList options2 = {"1","2","3","4","5","6"};
        index = options2.indexOf(info.numero);
        if(ok)
            info.numero = QInputDialog::getItem(this, "Test", "Inserisci il numero del test", options2, index, false, &ok);

        if(ok)
            info.note = QInputDialog::getText(this,"Note","Aggiungi delle note sul test",QLineEdit::Normal,info.note);

        if(ok)
            writeToFile(info, directory+GUIDAFILE);

        if(ok && info.guida.length()>0){
            QTimer::singleShot(1000, this, &ReportView::saveScreenshot);
            QTimer::singleShot(2000, this, &ReportView::saveTDR);
        }
    }
}

ReportView::~ReportView()
{
    delete ui;
}

QJsonObject ReportView::serialize(const ReportView::Info &obj) {
    QJsonObject jsonObj;
    jsonObj["modello"] = obj.modello;
    jsonObj["guida"] = obj.guida;
    jsonObj["part_number"] = obj.partNumber;
    jsonObj["serial_number"] = obj.serialNumber;
    jsonObj["bersaglio"] = obj.bersaglio;
    jsonObj["operatore"] = obj.operatore;
    jsonObj["note"] = obj.note;
    jsonObj["tipologia"] = obj.tipologia;
    jsonObj["numero"] = obj.numero;
    return jsonObj;
}

ReportView::Info ReportView::deserialize(const QJsonObject &jsonObj) {
    Info obj;
    obj.modello = jsonObj["modello"].toString();
    obj.guida = jsonObj["guida"].toString();
    obj.partNumber = jsonObj["part_number"].toString();
    obj.serialNumber = jsonObj["serial_number"].toString();
    obj.bersaglio = jsonObj["bersaglio"].toString();
    obj.operatore = jsonObj["operatore"].toString();
    obj.note = jsonObj["note"].toString();
    obj.tipologia = jsonObj["tipologia"].toString();
    obj.numero = jsonObj["numero"].toString();
    return obj;
}

void ReportView::writeToFile(const ReportView::Info &obj, const QString &filename) {
    QFile file(filename);
    if(file.exists()){
        file.remove();
    }
    if (file.open(QIODevice::ReadWrite | QIODevice::Text)) {
        QTextStream out(&file);
        QJsonDocument jsonDoc(serialize(obj));
        out << jsonDoc.toJson();
        file.close();
    } else {
        qDebug() << "Impossibile aprire il file" << filename<< "per la scrittura.";
    }
}

ReportView::Info ReportView::readFromFile(const QString &filename) {
    QFile file(filename);
    Info obj;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        QString jsonString = in.readAll();
        QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonString.toUtf8());
        obj = deserialize(jsonDoc.object());
        file.close();
    } else {
        qDebug() << "Impossibile aprire il file" << filename << "per la lettura.";
    }
    return obj;
}

QList<ChannelReport *> ReportView::sortByFrequency(QList<ChannelReport *> arr)
{
    QList<ChannelReport *> sorted;
    int len = arr.length();
    int freq; int idx = 0;
    for(int i=0;i<len;i++){
        int freqmin = 100000;
        //int nm = 0;
        for(int j=0;j<arr.length();j++){
            freq = arr[j]->frequency;
            if(freq<freqmin){
                freqmin = freq;
                idx = j;
            }
        }
        ChannelReport* obj = arr[idx];
        sorted.append(obj);
        arr.removeAt(idx);
    }

    return sorted;
}

QList<ChannelReport *> ReportView::setInformations(QList<ChannelReport *> arr)
{
    //modifica dell'array per accorpare e rimuovere le informazioni
    //ad esempio accorpare la misura del RTn16 agli stessi canali
    //aggiungere la stima dei lobi agli stessi canali
    for(int i=0;i<arr.length();i++){
        double span = arr[i]->span;
        int rtn16 = arr[i]->mainbang;
        int lev = arr[i]->level;
        double bw3 = arr[i]->bw3;
        int freq = arr[i]->frequency;
        QString lobes = arr[i]->sidelobes;

        if(span>=3 && bw3>0 && lev>1){
            //sidelobes
            for(int j=0;j<arr.length();j++){
                int freq_2 = arr[j]->frequency;
                if(freq == freq_2){
                    double span_2 = arr[j]->span;
                    //int rtn16_2 = arr[j]->mainbang;
                    int lev_2 = arr[j]->level;
                    double bw3_2 = arr[j]->bw3;
                    QString lobes_2 = arr[j]->sidelobes;
                    if(lobes_2 == "" && span_2<3 && bw3_2>0 && lev_2>1){
                        //BW3
                        arr[j]->sidelobes = lobes;
                        arr.removeAt(i);
                        i=-1;//resetto il ciclo per riniziare
                        break;
                    }
                }
            }
        }

        if(bw3<=0 && lev<=1 && rtn16>1){
            //mainbang
            for(int j=0;j<arr.length();j++){
                int freq_2 = arr[j]->frequency;
                if(freq == freq_2){
                    double span_2 = arr[j]->span;
                    int rtn16_2 = arr[j]->mainbang;
                    int lev_2 = arr[j]->level;
                    double bw3_2 = arr[j]->bw3;
                    if(span_2<3 && bw3_2>0 && lev_2>1 && rtn16_2<=0){
                        //BW3
                        arr[j]->mainbang = rtn16;
                        arr.removeAt(i);
                        i=-1;//resetto il ciclo per riniziare
                        break;
                    }
                }
            }
        }
    }
    return arr;
}

QList<ChannelReport *> ReportView::sortByDesaturation(QList<ChannelReport *> arr)
{
    QList<ChannelReport *> sorted;
    int len = arr.length();
    int desat; int idx = 0;
    for(int i=0;i<len;i++){
        int desatmin = 10000;
        for(int j=0;j<arr.length();j++){
            desat = arr[j]->mainbang;
            if(desat<desatmin){
                desatmin = desat;
                idx = j;
            }
        }
        ChannelReport* obj = arr[idx];
        sorted.append(obj);
        arr.removeAt(idx);
    }

    return sorted;
}

ChartView *ReportView::BW3View(QList<ChannelReport*> chs)
{
    if(PREVIEW){qDebug()<<"ChartView *ReportView::BW3View( length ="<<chs.length()<<")";}
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(11);
    asseX->setLabelFormat("%i");
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *series = new QtCharts::QLineSeries();

    int i=0, count=0, fr = 0, rep = 0;
    double maxbw=0, minbw=10;


    QList<ChannelReport*> tmp;

    for(i=0;i<chs.length();i++){
        //seleziono solo quelli con span più stretto
        if(chs[i]->span<=3 && chs[i]->bw3>0){
            tmp.append(chs[i]);
        }
    }

    if(tmp.length()==0){
        //se non ci sono li selezioni tutti
        for(i=0;i<chs.length();i++){
           if(chs[i]->bw3>0){
                tmp.append(chs[i]);
           }
        }
    }

    for(i=0;i<tmp.length();i++){
        series->append(tmp[i]->frequency,tmp[i]->bw3);
        if(tmp[i]->frequency == fr){
            rep += 1;
        }
        count += 1;
        fr = tmp[i]->frequency;
        if(tmp[i]->bw3>maxbw){ maxbw=tmp[i]->bw3; }
        if(tmp[i]->bw3<minbw){ minbw=tmp[i]->bw3; }
    }

    minbw = (round(minbw * 100.0)/100.0) - 0.01;
    maxbw = (round(maxbw * 100.0)/100.0) + 0.01;

    //double min = (riferimento==0 || minbw<(riferimento-(2*tolleranza))) ? minbw : riferimento-(2*tolleranza);
    double min = (riferimento==0 || minbw<(riferimento+(2*tolleranza))) ? minbw : riferimento+(2*tolleranza);
    double max = (riferimento==0 || maxbw>(riferimento+(2*tolleranza))) ? maxbw : riferimento+(2*tolleranza);

    asseY->setRange(min-0.01,max+0.01);

    asseX->setTickCount(count-rep);
    asseY->setTitleText("BeamWidth -3dB [°]");
    asseX->setTitleText("Frequency [MHz]");

    series->setName("Beamwidth -3dB");
    series->setColor(QColor(12, 102, 192));
    series->setPointsVisible(true);
    chart->addSeries(series);
    series->attachAxis(asseX);
    series->attachAxis(asseY);

    if(riferimento>0){
        //Linee di riferimento
        QtCharts::QLineSeries *refseries1 = new QtCharts::QLineSeries();
        refseries1->append(9300,riferimento+tolleranza);
        refseries1->append(9600,riferimento+tolleranza);
        refseries1->setPen(Qt::DashLine);
        refseries1->setColor(QColor(174, 174, 12));
        //refseries1->setName(QString::number(riferimento)+"°±"+QString::number(tolleranza)+"°");
        refseries1->setName(QString::number(riferimento)+"°+"+QString::number(tolleranza)+"°");
        chart->addSeries(refseries1);
        refseries1->attachAxis(asseX);
        refseries1->attachAxis(asseY);

        QtCharts::QLineSeries *refseries3 = new QtCharts::QLineSeries();
        refseries3->append(9300,riferimento+(tolleranza*2));
        refseries3->append(9600,riferimento+(tolleranza*2));
        refseries3->setPen(Qt::DashLine);
        refseries3->setColor(QColor(152, 22, 12));
        //refseries3->setName(QString::number(riferimento)+"°±"+QString::number(tolleranza*2)+"°");
        refseries3->setName(QString::number(riferimento)+"°+"+QString::number(tolleranza*2)+"°");
        chart->addSeries(refseries3);
        refseries3->attachAxis(asseX);
        refseries3->attachAxis(asseY);
    }

    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *ReportView::MAGView(QList<ChannelReport *> chs)
{
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(11);
    asseX->setLabelFormat("%i");
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *series = new QtCharts::QLineSeries();

    int i=0, count=0, fr = 0, rep = 0;

    QList<ChannelReport*> tmp;
    for(i=0;i<chs.length();i++){
        //seleziono solo quelli con span più stretto
        if(chs[i]->span<=3 && chs[i]->level>1){
            tmp.append(chs[i]);
        }
    }

    if(tmp.length()==0){
        //se non ci sono li selezioni tutti
        for(i=0;i<chs.length();i++){
           if(chs[i]->level>1){
                tmp.append(chs[i]);
           }
        }
    }

    for (i=0;i<tmp.length();i++) {
        series->append(tmp[i]->frequency,tmp[i]->level);
        if(tmp[i]->frequency == fr){
            rep += 1;
        }
        count += 1;
        fr = tmp[i]->frequency;
    }

    asseX->setTickCount(count-rep);
    asseY->setTitleText("Level [ud]");
    asseX->setTitleText("Frequency [MHz]");

    series->setName("Echo Level");
    series->setColor(QColor(152, 22, 12));
    series->setPointsVisible(true);
    chart->addSeries(series);
    series->attachAxis(asseX);
    series->attachAxis(asseY);

    //chart->legend()->hide();
    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *ReportView::VSWRView(QList<ChannelReport *> chs)
{
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(11);
    asseX->setLabelFormat("%i");
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *series = new QtCharts::QLineSeries();

    int i=0, count=0, fr = 0, rep = 0;
    bool serieFlag = false;
    QList<ChannelReport*> tmp;
    for(i=0;i<chs.length();i++){
        //seleziono solo quelli con span più stretto
        if(chs[i]->span<=3 && chs[i]->vswr>0 && chs[i]->level>1){
            tmp.append(chs[i]);
        }
    }

    if(tmp.length()==0){
        //se non ci sono li selezioni tutti
        for(i=0;i<chs.length();i++){
           if(chs[i]->vswr>0){
                tmp.append(chs[i]);
           }
        }
    }

    for (i=0;i<tmp.length();i++) {
        if(tmp[i]->vswr!=0){
            series->append(tmp[i]->frequency,tmp[i]->vswr);
            serieFlag = true;
        }

        if(tmp[i]->frequency == fr){
            rep += 1;
        }
        count += 1;
        fr = tmp[i]->frequency;
    }

    asseX->setTickCount(count-rep);
    asseY->setRange(1,1.4);
    asseY->setTitleText("VSWR");
    asseX->setTitleText("Frequency [MHz]");

    if(serieFlag){
        series->setName("VSWR");
        series->setColor(QColor(152, 22, 152));
        series->setPointsVisible(true);
        chart->addSeries(series);
        series->attachAxis(asseX);
        series->attachAxis(asseY);
    }

    //Linee di riferimento
    QtCharts::QLineSeries *refseries1 = new QtCharts::QLineSeries();
    refseries1->append(9300,VSWRRIS);
    refseries1->append(9600,VSWRRIS);
    refseries1->setPen(Qt::DashLine);
    //refseries1->setColor(QColor(12, 174, 12));
    refseries1->setColor(QColor(174, 174, 12));
    refseries1->setName(QString::number(VSWRRIS));
    chart->addSeries(refseries1);
    refseries1->attachAxis(asseX);
    refseries1->attachAxis(asseY);

    QtCharts::QLineSeries *refseries2 = new QtCharts::QLineSeries();
    refseries2->append(9300,VSWRNO);
    refseries2->append(9600,VSWRNO);
    refseries2->setPen(Qt::DashLine);
    //refseries2->setColor(QColor(174, 174, 12));
    refseries2->setColor(QColor(152, 22, 12));
    refseries2->setName(QString::number(VSWRNO));
    chart->addSeries(refseries2);
    refseries2->attachAxis(asseX);
    refseries2->attachAxis(asseY);

    //chart->legend()->hide();
    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *ReportView::MainbangView(QList<ChannelReport *> chs)
{
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(11);
    asseX->setLabelFormat("%i");
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *series = new QtCharts::QLineSeries();

    int i=0, count=0, fr = 0, rep = 0, max=0, min=1000;
    bool serieFlag = false;
    for (i=0;i<chs.length();i++) {
//        if(chs[i]->span>3){
//            continue;
//        }
        if(chs[i]->mainbang!=0){
            series->append(chs[i]->frequency,chs[i]->mainbang);
            max = chs[i]->mainbang>max ? chs[i]->mainbang : max;
            min = chs[i]->mainbang<min ? chs[i]->mainbang : min;
            serieFlag = true;
        }

        if(chs[i]->frequency == fr){
            rep += 1;
        }
        count += 1;
        fr = chs[i]->frequency;
    }

    asseX->setTickCount(count-rep);
    max = desaturationRef>max ? desaturationRef+5 : max;
    min = desaturationRef<min ? desaturationRef-5 : min;
    asseY->setRange(min,max);
    asseY->setTitleText("Mainbang desaturation [m]");
    asseX->setTitleText("Frequency [MHz]");

    if(serieFlag){
        series->setName("Desaturation RTN16");
        series->setColor(QColor(12, 152, 12));
        //series->setColor(QColor(12, 102, 192));
        series->setPointsVisible(true);
        chart->addSeries(series);
        series->attachAxis(asseX);
        series->attachAxis(asseY);
    }

    //Linee di riferimento
    QtCharts::QLineSeries *refseries = new QtCharts::QLineSeries();
    refseries->append(9300,desaturationRef);
    refseries->append(9600,desaturationRef);
    refseries->setPen(Qt::DashLine);
    refseries->setColor(QColor(174, 174, 12));
    //refseries1->setName(QString::number(riferimento)+"°±"+QString::number(tolleranza)+"°");
    refseries->setName(QString::number(desaturationRef)+"m");
    chart->addSeries(refseries);
    refseries->attachAxis(asseX);
    refseries->attachAxis(asseY);

    //chart->legend()->hide();
    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

void ReportView::saveScreenshot()
{
     ReportView::grab().toImage().save(directory+"/screnshot.png");
}

void ReportView::saveTDR()
{
    //creazione e stampa del TDR
    QString style = "<style></style>";

    QString body =
            "<table width='100%' cellpadding='4'>"
                "<tr>"
                    "<td width='99%' align='center' style='font-weight: bold; background-color: #ECECEC; border: 1px solid grey;'>VALUTAZIONE PRESTAZIONI ANTENNA CAMPO LONTANO SU BERSAGIO PUNTIFORME</td>"
                "</tr>"
                "<tr>"
                    "<td width='99%' align='center' style='border: 1px solid grey;'>SETUP PROVA: BERSAGLIO "+info.bersaglio.toUpper()+"</td>"
                "</tr>"
            "</table>"

            "<table width='100%' cellpadding='4' style='font-weight: bold; background-color: #ECECEC;'>"
                "<tr>"
                    "<td width='36%' align='center' style='border: 1px solid grey;'>Mode of operation</td>"
                    "<td width='10%' align='center' style='border: 1px solid grey;'>BW -3dB</td>"
                    "<td width='11%' align='center' style='border: 1px solid grey;'>Level</td>"
                    "<td width='9%'  align='center' style='border: 1px solid grey;'>VSWR</td>"
                    "<td width='12%' align='center' style='border: 1px solid grey;'>Sidelobes</td>"
                    "<td width='11%' align='center' style='border: 1px solid grey;'>Desat. P0</td>"
                    "<td width='10%' align='center' style='border: 1px solid grey;'>Risultato</td>"
                "</tr>"
            "</table>";

    //TABELLA BODY
    double ok=0,no=0,ris=0,tot=0; //variabili per risultati
    QList<freqres*> reslist;

    for (int i=0;i<canali.length();i++) {
        int ch = (canali[i]->frequency-9315)/20;
        //double bw3 = canali[i]->bw3;
        QString res = checkResult(canali[i]->bw3,canali[i]->vswr,canali[i]->sidelobes);
        freqres *ress = new freqres();

        ress->frequency = canali[i]->frequency;
        ress->result = res;
        reslist.append(ress);

        QString back = "#FFFFFF";
        if(res=="OK"){
            back = "#64E854";
            ok+=1;
        }else if(res=="NO"){
            back = "#E85454";
            no+=1;
        }else if(res=="RISERVA"){
            back = "#E8E654";
            ris+=1;
        }else{
            back = "#FFFFFF";
        }
        tot+=1;
        QString trow =  "<table width='100%' cellpadding='4'>"
                            "<tr>"
                                "<td width='36%' align='center' style='border: 1px solid grey; font-weight: bold;'>Pulse "+canali[i]->chirp+" @"+QString::number(canali[i]->frequency,'f',0) +" MHz CH"+ QString::number(ch,'f',0)+"</td>"
                                "<td width='10%' align='center' style='border: 1px solid grey; background-color:"+checkBW(canali[i]->bw3)+";'>"+QString::number(canali[i]->bw3,'f',3)+"°</td>"
                                "<td width='11%' align='center' style='border: 1px solid grey; '>"+QString::number(canali[i]->level,'f',0)+" ud</td>"
                                "<td width='9%'  align='center' style='border: 1px solid grey; background-color:"+checkVSWR(canali[i]->vswr)+";'>"+QString::number(canali[i]->vswr,'f',2)+"</td>"
                                "<td width='12%' align='center' style='border: 1px solid grey; background-color:"+checkLobes(canali[i]->sidelobes)+";'>"+canali[i]->sidelobes.toUpper()+"</td>"
                                "<td width='11%' align='center' style='border: 1px solid grey; background-color:"+checkDesat(canali[i]->mainbang)+";'>"+QString::number(canali[i]->mainbang,'f',0)+" m</td>"
                                "<td width='10%' align='center' style='border: 1px solid grey; background-color:"+back+";'>"+res+"</td>"
                            "</tr>"
                        "</table>";
        body+=trow;
    }

    //TROVO IL RISULTATO FINALE
    QString finalRes = "RISERVA";
    int res_ok=0, res_no=0;
    for(int i=0;i<reslist.length();i++){
        QString res = reslist[i]->result;
        if(res=="OK") res_ok+=1;
        if(res=="NO") res_no+=1;
    }

    if(res_ok==reslist.length()){finalRes="OK";}
    else if(res_no==reslist.length()){finalRes="NO";}

    QString resBack = "#E8E654";
    if(finalRes=="OK"){
        resBack = "#64E854";
    }else if(finalRes=="NO"){
        resBack = "#E85454";
    }

    //CREO IL FILE TDR
    QString gg = datetime.split("_")[0].right(2);
    QString yyyy = datetime.split("_")[0].left(4);
    QString mm = datetime.split("_")[0].right(4).left(2);
    QString nomefile = yyyy+mm+gg+"_TDR_"+info.partNumber.toUpper()+"_"+info.serialNumber.toUpper()+"_"+info.modello.toUpper()+"_"+info.guida.toUpper()+"_"+info.bersaglio.toUpper()+".pdf";
    QDir current = QDir::current();
    current.mkdir("TDR");
    QString parent = current.currentPath()+"/"+"TDR";

    //COSTRUISCO LE TABELLE
    QString header = getHeader(gg,mm,yyyy,finalRes,resBack,1);
    QString header2 = getHeader(gg,mm,yyyy,finalRes,resBack,2);

    QString allegati =  "<div>"
                            "<img src='"+directory+"/screnshot.png' alt='beamwith and level' width='610'>"
                            "<img src='"+directory+"/echo.png' alt='echo' width='610'>"
                        "</div>";

    QString tabellaCanali = ssrConfigurationTable(canali);

    QString mag9375result = "", mag9415result = "";
    for (int i=0;i<canali.length();i++) {
        //CHECK MAGNETRON
        if(canali[i]->frequency == 9375){
            mag9375result = checkResult(canali[i]->bw3,canali[i]->vswr,canali[i]->sidelobes);
        }
        if(canali[i]->frequency == 9415){
            mag9415result = checkResult(canali[i]->bw3,canali[i]->vswr,canali[i]->sidelobes);
        }
    }
    QString tabellaMagnetron =  "<table width='100%' cellpadding='4'>"
                                    "<tr>"
                                        "<td width='99%' align='center' style='font-weight: bold; border: 1px solid grey; background-color: #ECECEC;'>SISTEMI MAGNETRON</td>"
                                    "</tr>"
                                "</table>"
                                "<table width='100%' cellpadding='4' >"
                                    "<tr>"
                                        "<td width='79%' align='left' style='font-weight: bold; border: 1px solid grey;'>MAGNETRON @9375MHz</td>"
                                        "<td width='20%' align='center' style='border: 1px solid grey; background-color:"+getBackgroung(mag9375result)+";'>"+mag9375result+"</td>"
                                    "</tr>"
                                    "<tr>"
                                        "<td width='79%' align='left' style='font-weight: bold; border: 1px solid grey;'>MAGNETRON @9410MHz</td>"
                                        "<td width='20%' align='center' style='border: 1px solid grey; background-color:"+getBackgroung(mag9415result)+";'>"+mag9415result+"</td>"
                                    "</tr>"
                                "</table>";

    QString regioneBassaResult = checkModo(canali, 2, 4, 3);
    QString regioneAltaResult = checkModo(canali, 6, 8, 7);
    QString tabelleRegione = "<table width='100%' cellpadding='4'>"
                               "<tr>"
                                   "<td width='99%' align='center' style='font-weight: bold; border: 1px solid grey; background-color: #ECECEC;'>COMBINAZIONE CANALI SSR REGIONALE</td>"
                               "</tr>"
                            "</table>"
                            "<table width='100%' cellpadding='4' >"
                               "<tr>"
                                   "<td width='79%' align='left' style='font-weight: bold; border: 1px solid grey;'>FREQ. BASSE [CH2/CH3/CH4]</td>"
                                   "<td width='20%' align='center' style='border: 1px solid grey; background-color:"+getBackgroung(regioneBassaResult)+";'>"+regioneBassaResult+"</td>"
                               "</tr>"
                               "<tr>"
                                   "<td width='79%' align='left' style='font-weight: bold; border: 1px solid grey;'>FREQ. ALTE [CH6/CH7/CH8]</td>"
                                   "<td width='20%' align='center' style='border: 1px solid grey; background-color:"+getBackgroung(regioneAltaResult)+";'>"+regioneAltaResult+"</td>"
                               "</tr>"
                            "</table>";

    QString tabelle =  "<table width='100%' cellpadding='4'>"
                            "<tr>"
                                "<td width='50%'>" + tabellaCanali + "</td>"
                                "<td width='50%'>" + tabelleRegione + tabellaMagnetron + "</td>"//per tabella magnetron e piano regionale
                            "</tr>"
                        "</table>";


    QString appendice =  tabelle+
                            "<div>"
                                "<p>Allegati/Note:</p>"
                                "<p>SQUINT: "+QString::number(squint,'f',2)+" °/200MHz | Beamwidth H Ref.(-3dB) Antenna "+info.modello+" &lt; "+QString::number(riferimento,'f',2)+"° +/- "+QString::number(tolleranza,'f',2)+"° | VSWR &lt; 1.2 </p>"
                                "<p>"+info.note+"</p>"
                                "<p>_____________________________</p>"
                            "</div";

    QPrinter printer(QPrinter::PrinterResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    //printer.setPaperSize(QPrinter::A4);
    //printer.setPageSize(QPageSize(QPageSize::A4));
    printer.setPageSize(QPrinter::A4);
    //printer.setFullPage(true);
    printer.setOutputFileName(parent+"/"+nomefile);
    //printer.setPageMargins(QMarginsF(1, 1, 1, 1));

    QTextDocument document;
    QTextCursor cursor(&document);

    cursor.insertHtml("<html><head>"+style+"</head><body>");

    //cursor.insertHtml("<html><head>"+style+"</head><body>"+header+body+appendice);
    cursor.insertHtml(header+body+appendice);

    cursor.insertText("_");
    QTextBlockFormat pageBreakFormat;
    pageBreakFormat.setPageBreakPolicy(QTextFormat::PageBreak_AlwaysAfter);
    cursor.insertBlock(pageBreakFormat);
    cursor.insertText("______________________________");
    cursor.insertHtml(header2+allegati);

    cursor.insertHtml("</body></html>");

    document.print(&printer);

    QString program = "explorer.exe";
    QStringList arguments;
    QString quotedPath =  QDir::toNativeSeparators(parent+"/"+nomefile);
    arguments << "/open," << quotedPath;
    QProcess::startDetached(program, arguments);
}

QString ReportView::checkResult(double bw, double vr, QString lobi, int desaturation, int P)
{
    if(riferimento>0){

        double actual_bw = std::floor(bw * 100.0) / 100.0; // Arrotonda a due decimali sempre per difetto

        if(lobi=="no"){ return "NO"; }
        if(vr > VSWRNO){ return "NO"; }
        if(actual_bw>(riferimento+(tolleranza*2))){ return "NO"; }

        if(P==0){
            if(desaturation > desaturationRef){return "RISERVA";}
        }
        //else
        {
            if(vr > VSWRRIS){ return "RISERVA"; }
            if(actual_bw>(riferimento+(tolleranza))){ return "RISERVA"; }
        }

        return "OK";

    }else{ return ""; }

    return "";
}

QString ReportView::checkBW(double bw)
{
    double actual_bw = std::floor(bw * 100.0) / 100.0; // Arrotonda a due decimali sempre per difetto

    if(PREVIEW){qDebug()<<"checkBW" << actual_bw << "<=" << (riferimento+(tolleranza*2)) << " = " << (actual_bw<=(riferimento+(tolleranza*2)));}
     if(riferimento>0 && actual_bw>0){
         if(actual_bw>(riferimento+(tolleranza*2))){
             //NO
             return "#E85454";
         }else if(actual_bw>(riferimento+(tolleranza))){
             //RISERVA
             return "#E8E654";
         }
     }
    return "#FFFFFF";
}

QString ReportView::checkVSWR(double vswr)
{
    if(vswr >= VSWRNO){
        return "#E85454";
    }else if((vswr >= VSWRRIS)){
        return "#E8E654";
    }
    return "#FFFFFF";
}

QString ReportView::checkLobes(QString lobi)
{
    if(lobi=="no"){
        return "#E85454";
    }

    return "#FFFFFF";
}

QString ReportView::checkDesat(int mainbang)
{
    if((mainbang >= desaturationRef)){
            return "#E8E654";
        }
    return "#FFFFFF";
}

QString ReportView::checkModo(QList<ChannelReport *> chs, int chP0, int chP1, int chP2)
{
    QString risultato = "OK";
    bool chP0flag = false, chP1flag = false, chP2flag = false;
    for (int i=0;i<chs.length();i++) {
        //CHECK PIANO REGIONALE
        int ch = (chs[i]->frequency-9315)/20;
        int P = 1;
        if(ch==chP0){
            chP0flag = true;
            P = 0;
        }
        if(ch==chP1){
            chP1flag = true;
            P = 1;
        }
        if(ch==chP2){
            chP2flag = true;
            P = 2;
        }
        //se ho trovato un risultato NO termino la ricerca
        //if(regioneBassaResult == "NO"){
        //   continue;
        //}

        //forzo il valore di VSWR per il canale 3 che ha interferenze
        //if(ch == 3)
        //    chs[i]->vswr = chs[i-1]->vswr;

        QString chResult = checkResult(chs[i]->bw3,chs[i]->vswr,chs[i]->sidelobes,chs[i]->mainbang,P);
        if((ch==chP0 || ch==chP1 || ch==chP2)){
            if(chResult=="NO"){
                risultato = "NO";
            }
            //if((ch==chP1 || ch==chP2) && chResult=="RISERVA" && risultato!="NO"){
            if(chResult=="RISERVA" && risultato!="NO"){
                risultato = "RISERVA";
            }
        }
    }
    if((!chP0flag || !chP1flag || !chP2flag)){
        risultato = "";
    }
    return risultato;
}

QString ReportView::ssrConfigurationTable(QList<ChannelReport *> chs)
{
    QString tabella = "<table width='100%' cellpadding='4'>"
                                    "<tr>"
                                        "<td width='99%' align='center' style='font-weight: bold; border: 1px solid grey; background-color: #ECECEC;'>"
                                            "COMBINAZIONI CANALI SSR STANDARD"
                                        "</td>"
                                    "</tr>"
                               "</table>"
                               "<table width='100%' cellpadding='4' >"
                                    "<tr>"
                                        "<td width='18%' align='left' style='font-weight: bold; border: 1px solid grey;'>#</td>"
                                        "<td width='18%' align='left' style='font-weight: bold; border: 1px solid grey;'>@P0</td>"
                                        "<td width='18%' align='left' style='font-weight: bold; border: 1px solid grey;'>@P1</td>"
                                        "<td width='18%' align='left' style='font-weight: bold; border: 1px solid grey;'>@P2</td>"
                                        "<td width='27%' align='center' style='font-weight: bold; border: 1px solid grey;'>Risultato</td>"
                                    "</tr>";

    QList<Modo> configurazioni;
    double desat_mean = 0;
    int tot_modi = 0;
    for(int chP0 = 0; chP0<10; chP0++){
        int desaturazione = 0; double bw3chP0 = 0;
        for (int i=0;i<chs.length();i++) {
            int ch = (chs[i]->frequency-9315)/20;
            if(ch==chP0){
                desaturazione = chs[i]->mainbang;
                bw3chP0 = chs[i]->bw3;
            }
        }
        for(int chP1 = 0; chP1<10; chP1++){
            double bw3chP1 = 0;
            for (int i=0;i<chs.length();i++) {
                int ch = (chs[i]->frequency-9315)/20;
                if(ch==chP1){
                    bw3chP1 = chs[i]->bw3;
                }
            }
            for(int chP2 = 0; chP2<10; chP2++){
                double bw3chP2 = 0;
                for (int i=0;i<chs.length();i++) {
                    int ch = (chs[i]->frequency-9315)/20;
                    if(ch==chP2){
                        bw3chP2 = chs[i]->bw3;
                    }
                }

                if((chP0!=chP1 && chP0!=chP2 && chP1!=chP2) && //i canali sono tutti diversi
                    (abs(chP1-chP0)==2) && //P1 è distante 2 canali da P0
                    ((abs(chP2-chP1)>=2) && (abs(chP2-chP0)>=2)) && //P2 è distante almeno 2 canali da P1 e P0
                    ((chP0 > chP1 && chP0 > chP2) || (chP0 < chP1 && chP0 < chP2)) ) //P0 è sopra P1 e P2 || P0 è sotto P1 e P2
                {
                    //la configurazione è valida
                    Modo modo;
                    modo.chP0 = chP0;
                    modo.chP1 = chP1;
                    modo.chP2 = chP2;
                    modo.risultato = checkModo(chs,chP0, chP1, chP2);
                    modo.desaturazione = desaturazione;
                    modo.bw3chP0 = bw3chP0;
                    modo.bw3chP1 = bw3chP1;
                    modo.bw3chP2 = bw3chP2;
                    modo.peso = 0;

                    desat_mean += desaturazione;
                    tot_modi += 1;

                    configurazioni.append(modo);
                }
            }
        }
    }

    desat_mean = desat_mean / tot_modi;

    for(int i=0; i<configurazioni.length(); i++){
        configurazioni[i].peso = configurazioni[i].bw3chP0+
                                 configurazioni[i].bw3chP1+
                                 configurazioni[i].bw3chP2+
                                 (double(configurazioni[i].desaturazione)/(2.*desat_mean));

        //qDebug()<<"MODO"<<configurazioni[i].chP0<<configurazioni[i].chP1<<configurazioni[i].chP2<<configurazioni[i].desaturazione<<"PESO"<<configurazioni[i].peso;
    }

    // popolo la lista da ordinare
    QList<Modo> confOrdinate;
    for(int i=0; i<configurazioni.length(); i++){ confOrdinate.append(configurazioni[i]); }
    // Ordinamento
    std::sort(confOrdinate.begin(), confOrdinate.end(), [](const Modo &a, const Modo &b) {
        //if (a.desaturazione != b.desaturazione) {
        //    return a.desaturazione < b.desaturazione; // Ordina per desaturazione crescente
        //} else {
        //return (a.bw3chP2+a.bw3chP1+a.bw3chP0+(a.desaturazione/desat_mean/2)) < (b.bw3chP2+b.bw3chP1+b.bw3chP0+(b.desaturazione/desat_mean/2)); // Ordina per i canali con somma di BW3 crescente
        //}

        return a.peso < b.peso;
    });

    //popolo la tabella
    int num = 1;//, len=(confOrdinate.length()>4) ? 6 : confOrdinate.length()+2; bool flagStandard = false;
    QString border = "1px solid grey;";
    for(int i=0;i<confOrdinate.length();i++){
        //if(confOrdinate[i].risultato=="OK" && confOrdinate[i].chP0==5 && confOrdinate[i].chP1==3 && confOrdinate[i].chP2==7){
        //if(confOrdinate[i].risultato!="NO" && confOrdinate[i].chP0==5 && confOrdinate[i].chP1==3 && confOrdinate[i].chP2==7){
        //if(confOrdinate[i].chP0==5 && confOrdinate[i].chP1==3 && confOrdinate[i].chP2==7){
        if(confOrdinate[i].chP0==6 && confOrdinate[i].chP1==4 && confOrdinate[i].chP2==2){
            //se la configurazione STANDARD 6-4-2, la metto per prima e la rimuovo dalla lista (OLD 5-3-7)
            //flagStandard = true;
            border = "2px solid black;";
            tabella +=  "<tr>"
                            "<td width='18%' align='left' style='font-weight: bold; border:"+border+"'>STD</td>"
                            "<td width='18%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP0,'f',0)+"</td>"
                            "<td width='18%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP1,'f',0)+"</td>"
                            "<td width='18%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP2,'f',0)+"</td>"
                            "<td width='27%'  align='center' style='border: "+border+"px solid grey; background-color: "+getBackgroung(confOrdinate[i].risultato)+";'>"+confOrdinate[i].risultato+"</td>"
                        "</tr>";
            // num += 1;
            confOrdinate.removeAt(i);
            //len -= 1;
        }
    }

    border = "1px solid grey;";
    for(int i=0;i<confOrdinate.length();i++){
        if(confOrdinate[i].risultato=="OK" /* || confOrdinate[i].risultato=="RISERVA"*/){
            if(num==1){ border = "2px solid green;"; }
            else { border = "1px solid grey;"; }
            tabella +=  "<tr>"
                            "<td width='15%' align='left' style='font-weight: bold; border:"+border+"'>"+QString::number(num,'f',0)+"</td>"
                            "<td width='19%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP0,'f',0)+"</td>"
                            "<td width='19%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP1,'f',0)+"</td>"
                            "<td width='19%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP2,'f',0)+"</td>"
                            "<td width='27%'  align='center' style='border: "+border+"px solid grey; background-color: "+getBackgroung(confOrdinate[i].risultato)+";'>"+confOrdinate[i].risultato+"</td>"
                        "</tr>";
            if(num >= 3){ break; } //stampo solo le prime 3 configurazioni OK
            num += 1;
        }
    }

    // se non ho 3 configurazioni OK, aggiungo quelle in RISERVA
    if(num < 3){
        for(int i=0;i<confOrdinate.length();i++){
            if(/*confOrdinate[i].risultato=="OK" ||*/ confOrdinate[i].risultato=="RISERVA"){
                if(num==1){ border = "2px solid green;"; }
                else { border = "1px solid grey;"; }
                tabella +=  "<tr>"
                                "<td width='15%' align='left' style='font-weight: bold; border:"+border+"'>"+QString::number(num,'f',0)+"</td>"
                                "<td width='19%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP0,'f',0)+"</td>"
                                "<td width='19%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP1,'f',0)+"</td>"
                                "<td width='19%' align='left' style='border:"+border+"'>CH"+QString::number(confOrdinate[i].chP2,'f',0)+"</td>"
                                "<td width='27%'  align='center' style='border: "+border+"px solid grey; background-color: "+getBackgroung(confOrdinate[i].risultato)+";'>"+confOrdinate[i].risultato+"</td>"
                            "</tr>";
                if(num >= 3){ break; } //stampo solo le prime 3 configurazioni
                num += 1;
            }
        }
    }

    tabella += "</table>";

    return tabella;
}

QString ReportView::getBackgroung(QString result)
{
    QString background = "#FFFFFF";
    if(result=="OK"){background = "#64E854";}
    else if(result=="NO"){background = "#E85454";}
    else if(result=="RISERVA"){background = "#E8E654";}
    return background;
}

QString ReportView::getHeader(QString gg, QString mm, QString yyyy, QString finalRes, QString resBack, int numPage)
{
    QString header =    "<table width='100%' cellpadding='4' border='1'>"
                            "<tr>"
                                "<th width='100%' valign='middle'>"
                                    "<h3>TEST DATA REPORT</h3>"
                                    "<p>"+info.tipologia.toUpper()+"</p>"
                                "</th>"
                            "</tr>"
                        "</table>"
                        "<table width='100%' cellpadding='4'>"
                            "<tr>"
                                "<td width='50%' style='border: 1px solid grey;'>"
                                    "<p>Quality Assurance Manager Sign:</p>"
                                    "<p>______________________________________________</p>"
                                "</td>"
                                "<td width='25%' align='center' valign='middle' style='border: 1px solid grey; background-color:"+resBack+";'>"
                                    "<p>Risultato</p>"
                                    "<p style='font-weight: bold;'>"+finalRes+"</p>"
                                "</td>"
                                "<td width='24%' align='center' valign='middle' style='border: 1px solid grey;'>"
                                    "<p>"+ gg +"/"+ mm +"/"+ yyyy +"</p>"
                                    "<p>Pag. "+QString::number(numPage,'f',0)+" di 2</p>"
                                "</td>"
                            "</tr>"
                        "</table>"
                        "<table width='100%' cellpadding='4'>"
                            "<tr>"
                                "<td width='25%' style='border: 1px solid grey;'>"
                                    "<p>DOC.: TDR</p>"
                                    "<p>N. TEST: "+info.numero+"</p>"
                                "</td>"
                                "<td width='25%' style='border: 1px solid grey;'>"
                                    "<p>SERIALE GUIDA:</p>"
                                    "<p style='font-weight: bold;'>"+info.guida+"</p>"
                                "</td>"
                                "<td width='25%' style='border: 1px solid grey;'>"
                                    "<p>MODELLO ANTENNA:</p>"
                                    "<p>"+info.modello+"</p>"
                                "</td>"
                                "<td width='24%' style='border: 1px solid grey;'>"
                                    "<p>OPERATORE:</p>"
                                    "<p>"+info.operatore.toUpper()+"</p>"
                                "</td>"
                            "</tr>"
                        "</table>";

    return header;
}
