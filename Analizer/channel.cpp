#include "channel.h"
#include "chart.h"
#include <QScatterSeries>
#include <QValueAxis>

Channel::Channel(QList<ILAFile *> filelist, QString dir, double ros, double tol, double ref, QObject *parent) :
    QObject(parent)
{
    if(PREVIEW){qDebug()<<"New Channel" << dir;}
    files = filelist;
    directory = dir;
    QString direct = dir.split("/").last();
    if(direct.split("_").length()>5){
        QString fr = direct.split("_")[5];
        fr.remove(0,4);
        frequency = fr.toInt();
    }else{
        frequency = 0;
    }

    vswr = ros;
    tolleranza=tol;
    riferimento=ref;
    //sidelobes = "";

    QList<double> arrbw6;
    QList<double> arrbw10;
    QList<double> arrbw20;
    QList<double> arrlevud;
    QList<double> arrrt60;
    QList<double> arrspan;
    QList<double> arrcenter;
    QList<double> arrsn;
    double maxmag = 0;
    for(int i=0;i<files.length();i++){
        if(!files[i]->corrupted && files[i]->maxMag()>maxmag){
            maxmag = files[i]->maxMag();
        }
    }

    for(int i=0;i<files.length();i++){
        if((!files[i]->corrupted && files[i]->maxMag()>maxmag-6) || files[i]->mainbang){
            arrbw3.append(files[i]->beamWidth3());
            arrbw6.append(files[i]->beamWidth6());
            arrbw10.append(files[i]->beamWidth10());
            arrbw20.append(files[i]->beamWidth20());
            arrmag.append(files[i]->maxMag());
            arrnoise.append(files[i]->clutter());
            arrlevud.append(invdb(files[i]->level()));
            arrspan.append(files[i]->span);
            arrcenter.append(files[i]->center());
            arrrt60.append(files[i]->rt60);
            arrsn.append((files[i]->maxMag()-files[i]->clutter())/2);
        }
    }

    bw3 = (arrbw3.length()>0) ? mediana(arrbw3) : 0;
    mag = (arrmag.length()>0) ? mediana(arrmag) : 0;
    noise = (arrnoise.length()>0) ? mediana(arrnoise) : 0;

    rt60 = (arrrt60.length()>0) ? mediana(arrrt60) : 0;
    bw6 = (arrbw6.length()>0) ? mediana(arrbw6) : 0;
    bw10 = (arrbw10.length()>0) ? mediana(arrbw10) : 0;
    bw20 = (arrbw20.length()>0) ? mediana(arrbw20) : 0;
    levud = (arrlevud.length()>0) ? mediana(arrlevud) : 0;
    span = (arrspan.length()>0) ? mediana(arrspan) : 0;
    center = (arrcenter.length()>0) ? mediana(arrcenter) : 0;

    writeReport();

}

Channel::~Channel()
{
    arrbw3.clear(); arrnoise.clear(); arrmag.clear();
    //arrbw6.clear(); arrbw10.clear(); arrbw20.clear(); arrlevud.clear();
}

QString Channel::checkSidelobes()
{
    int no=0,ok=0,tot=0;
    foreach(ILAFile* file, files){
        if(file->sidelobes == "no"){
            no+=1;
        }
        if(file->sidelobes == "ok"){
            ok+=1;
        }
        tot+=1;
    }
    if(no>0 && (no-ok)>0){
        return "no";
    }else if(ok>0){
        return "ok";
    }

    return "";

}

void Channel::writeReport()
{
    if(PREVIEW){qDebug()<<"writeReport"<<directory;}

    QFile file(directory+REPFILE);
    if(file.exists()){
        file.remove();
    }
    file.open(QIODevice::ReadWrite | QIODevice::Text);
    QTextStream stream(&file);

    double maxmag = 0;
    for(int i=0;i<files.length();i++){
        if(!files[i]->corrupted && files[i]->maxMag()>maxmag){
            maxmag = files[i]->maxMag();
        }
    }

    for(int i=0;i<files.length();i++){
        if((!files[i]->corrupted && files[i]->maxMag()>maxmag-6) || files[i]->mainbang){
            stream << files[i]->nome << ","                                     //0
                   << QString::number(invdb(files[i]->level()),'f',0) << ","    //1
                   << QString::number(files[i]->beamWidth3(),'f',3) << ","      //2
                   << QString::number(files[i]->span,'f',3) << ","              //3
                   << QString::number(files[i]->beamWidth10(),'f',3) << ","     //4
                   << QString::number(files[i]->beamWidth6(),'f',3) << ","      //5
                   << QString::number(files[i]->beamWidth20(),'f',3) << ","     //6
                   << files[i]->corrupted << ","                                //7
                   << QString::number(files[i]->center(),'f',3) <<","           //8
                   << files[i]->sidelobes<<","                                  //9
                   << QString::number(files[i]->rt60,'f',0)                     //10
                   << "\n";
        }
    }

    //QString risultato = checkResult(bw3,vswr,false);
    stream << "DATI_" << QString::number(frequency,'f',0) << "_"    //1
           << QString::number(center,'f',3) << "_"                  //2
           << QString::number(db(levud),'f',2) << "_"               //3
           << QString::number(noise,'f',1) << "_"                   //4
           << QString::number(bw3,'f',3) << "_"                     //5
           << QString::number(bw10,'f',3) << "_"                    //6
           << QString::number(span,'f',3) << "_"                    //7
           //<< medBias
           << "_"                                                   //8
           //<< medOFFS
           << "_"                                                   //9
           << QString::number(bw6,'f',3) << "_"                     //10
           << QString::number(bw20,'f',3) << "_"                    //11
           //<< medBW3C
           << "_"                                                   //12
           << QString::number(vswr,'f',2) << "_"                    //13
           //<< chirp
           << "_"                                                   //14
           << checkSidelobes() << "_"                               //15
           << rt60                                                  //16
           << "\n";

    file.close();

}

ChartView *Channel::bw3View()
{
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(7);
    //asseX->setLabelFormat("%i");
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QScatterSeries *series = new QtCharts::QScatterSeries();

    double maxbw=0;double minbw=10;
    for (int i=0;i<arrbw3.length();i++) {
        series->append(arrmag[i],arrbw3[i]);
        if(arrbw3[i]>maxbw){ maxbw=arrbw3[i]; }
        if(arrbw3[i]<minbw){ minbw=arrbw3[i]; }
    }
    asseX->setTitleText("Signal Level [dBud]");
    asseY->setTitleText("BeamWidth -3dB [°]");

    series->setName("BEAMWIDTH -3db");
    series->setColor(QColor(62, 10, 244));
    series->setPointsVisible(true);
    chart->addSeries(series);
    series->attachAxis(asseX);
    series->attachAxis(asseY);
    minbw = (round(minbw * 100.0)/100.0) - 0.01;
    maxbw = (round(maxbw * 100.0)/100.0) + 0.01;
    asseY->setRange(minbw,maxbw);

    if(riferimento>0){
        double min = (minbw<(riferimento-(2*tolleranza))) ? minbw : riferimento-(2*tolleranza);
        double max = (maxbw>(riferimento+(2*tolleranza))) ? maxbw : riferimento+(2*tolleranza);
        asseY->setRange(min,max);

        QtCharts::QLineSeries *refseries1 = new QtCharts::QLineSeries();
        refseries1->append(0,riferimento+tolleranza);
        refseries1->append(1000,riferimento+tolleranza);
        refseries1->setPen(Qt::DashLine);
        refseries1->setColor(QColor(12, 174, 12));
        refseries1->setName("Reference "+QString::number(riferimento)+"°±"+QString::number(tolleranza)+"°");
        chart->addSeries(refseries1);
        refseries1->attachAxis(asseX);
        refseries1->attachAxis(asseY);
        QtCharts::QLineSeries *refseries2 = new QtCharts::QLineSeries();
        refseries2->append(0,riferimento-tolleranza);
        refseries2->append(1000,riferimento-tolleranza);
        refseries2->setPen(Qt::DashLine);
        refseries2->setColor(QColor(12, 174, 12));
        chart->addSeries(refseries2);
        refseries2->attachAxis(asseX);
        refseries2->attachAxis(asseY);
    }

    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *Channel::snView()
{
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(7);
    //asseX->setLabelFormat("%i");
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *serieM = new QtCharts::QLineSeries();
    QtCharts::QLineSeries *serieN = new QtCharts::QLineSeries();
    QtCharts::QLineSeries *serieSN = new QtCharts::QLineSeries();

    //double max=0;double min=10;

    for (int i=0;i<arrbw3.length();i++) {
        serieM->append(i,arrmag[i]);
        serieN->append(i,arrnoise[i]);
        serieSN->append(i,arrmag[i]-arrnoise[i]);
        //if(arrmag[i]>max){ max=arrmag[i]; }
        //if(arrnoise[i]<min){ min=arrnoise[i]; }
    }

    //asseX->setTitleText("Signal Level [dBud]");
    asseY->setTitleText("dB");
    asseY->setRange(0,100);

    serieM->setName("Level");
    serieM->setColor(QColor(10, 10, 10));
    chart->addSeries(serieM);
    serieM->attachAxis(asseX);
    serieM->attachAxis(asseY);
    serieM->setPointsVisible(true);

    serieSN->setName("S/N");
    serieSN->setColor(QColor(10, 152, 10));
    chart->addSeries(serieSN);
    serieSN->attachAxis(asseX);
    serieSN->attachAxis(asseY);
    serieSN->setPointsVisible(true);

    serieN->setName("Clutter");
    serieN->setColor(QColor(152, 10, 10));
    chart->addSeries(serieN);
    serieN->attachAxis(asseX);
    serieN->attachAxis(asseY);
    serieN->setPointsVisible(true);

    //chart->legend()->hide();
    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;

}

//QString Channel::checkResult(double bw, double vr, bool lobi)
//{

//    if(lobi){
//        return "NO";
//    }

//    if(riferimento>0){
//        if(vr >= VSWRNO){
//            return "NO";
//        }else if((vr >= VSWRRIS) && (bw<=(riferimento+(tolleranza*2)) && bw>=(riferimento-(tolleranza*2))) ){
//            return "RISERVA";
//        }

//        if(bw<=(riferimento+tolleranza) && bw>=(riferimento-tolleranza)){
//            return "OK";
//        }else if(bw<=(riferimento+(tolleranza*2)) && bw>=(riferimento-(tolleranza*2))){
//            return "RISERVA";
//        }else{
//            return "NO";
//        }
//    }else{
//        return "";
//    }

//    return "";

//}
