#include "analizer.h"
#include "compressionview.h"
#include "ui_analizer.h"
// #include "chart.h"

#include "channel.h"
#include "fileview.h"
#include "channelview.h"
#include "reportview.h"
#include "sidelobesview.h"

#include <QValueAxis>
#include <QSplineSeries>
#include <QMenu>

#include <QtMath>
#include <math.h>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileDialog>
#include <QCheckBox>
#include <QProcess>
#include <QInputDialog>
#include <QThread>
#include <QTimer>

const int distjole = 8670;
const int distfabrizia = 13920;
const int distdavide = 14130;
const int distvongola = 18390;
const int distpennina = 27165;

Analizer::Analizer(QWidget *parent,
                   QString directory,
                   QString target,
                   QString ant
                   ) :
    QWidget(parent),
    ui(new Ui::Analizer)
{
    qDebug() << "new Analizer::Analizer()";
    ui->setupUi(this);
    setAttribute(Qt::WA_DeleteOnClose);
    ui->fileList->setContextMenuPolicy(Qt::CustomContextMenu);

    currDir = chirpName = "";
    currCh = nullptr;
    currRow = -1;
    locked = forceStop = false;
    antenna = "---";
    msps = riferimento = tolleranza = mainbangRef = refChirpLen = totalFiles = parsedFiles = 0;
    refChirp=NULL;
    files.clear(); channels.clear();

    editing = parsing = firstime = forceStop = false;
    ui->progressBar->hide();
    ui->cancelButton->hide();
    progressTimer = nullptr;
    ui->fileList->setSortingEnabled(false);
    ui->targetSpinBox->setEnabled(false);
    ui->targetSpinBox->setValue(distjole);

    antenne.clear();
    QFile file("./antenne.txt");

    if(file.exists()){
        QString line;
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&file);
            while (!stream.atEnd()){
                line = stream.readLine();
                QStringList riga = line.split(',');
                antenne.append(riga);
            }
            file.close();
        }
    }
    foreach(QStringList antenna, antenne){
        ui->antennaComboBox->addItem(antenna[0]);
    }

    selectAntenna(ant);

    //Imposto la larghezza delle colonne
    ui->fileList->setColumnWidth(0,20);
    for(int i=1;i<4;i++){
        ui->fileList->setColumnWidth(i,100);
    }
    ui->fileList->setColumnWidth(4,170);
    for(int i=5;i<ui->fileList->columnCount();i++){
        ui->fileList->setColumnWidth(i,60);
    }

    if(directory.length()>0){
        ui->trgComboBox->setCurrentIndex(5);
        automaticStart(directory,target,antenna);
    }else{
        openDirectory(QDir::currentPath()+"/ilaRecordings");
    }

}

Analizer::~Analizer()
{
    if(PREVIEW){qDebug()<<"Analizer::~Analizer()";}
    foreach(ILAFile* file, files){ delete file; }
    foreach(Channel* ch, channels){ delete ch; }
    files.clear(); channels.clear();
    //IlaAnalizer = nullptr;
    delete ui;
}

void Analizer::automaticStart(QString directory, QString target, QString antenna)
{
    if(locked){
        return;
    }

    if(directory.length()>0){
        selectAntenna(antenna);
        firstime = true;
        openDirectory(directory);

        if(target=="Jole"){
            ui->trgComboBox->setCurrentIndex(0);
        }else if(target=="Fabrizia"){
             ui->trgComboBox->setCurrentIndex(1);
        }else if(target=="Davide"){
             ui->trgComboBox->setCurrentIndex(2);
        }else if(target=="Vongola"){
            ui->trgComboBox->setCurrentIndex(3);
        }else if(target=="Pennina"){
            ui->trgComboBox->setCurrentIndex(4);
        }else{
            ui->trgComboBox->setCurrentIndex(5);
            ui->targetSpinBox->setValue(target.replace(",",".").toInt());
        }

        switchOperation();
    }
}

void Analizer::openDirectory(QString newDir)
{
    if(PREVIEW){qDebug()<<"Analizer::openDirectory("<<newDir<<")";}
    resetView();
    ui->dirLabel->setText(newDir);
    QDir dir;
    dir.cd(newDir);
    currDir = newDir;
    QString direct = newDir.split("/").last();
    QStringList filters;
    filters.append("*.zip");
    filters.append("*ADC*.txt");
    //filters.append("*AAA*.txt");
    filters.append("riepilogo.txt");
    QStringList l = dir.entryList(filters,QDir::NoFilter,QDir::Name);

    int row = 0;
    QString nmfl = REPFILE;
    nmfl.remove(0,1);

    foreach(auto f,l){
//        if(f.indexOf("AAA")!=-1){
//            QFile::remove(currDir+"/"+f);
//            continue;
//        }

        if(f==nmfl){
            continue;
        }

        ui->fileList->insertRow(0);
        for (int k=0;k<ui->fileList->columnCount();k++){
            QTableWidgetItem* p = new QTableWidgetItem();
            p->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
            ui->fileList->setItem(row,k,p);
        }
        ui->fileList->item(row,1)->setText(f);
        //ui->fileList->item(row,10)->setFlags(Qt::ItemIsEditable);
    }

    //Aggiungo le cartelle alla tabella
    QStringList all_dirs;
    if(1==1){
        QDirIterator directories(currDir, QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
        while(directories.hasNext()){
            directories.next();
            all_dirs << directories.filePath();
        }
        foreach(QString dir, all_dirs){
            ui->fileList->insertRow(0);
            for (int k=0;k<ui->fileList->columnCount();k++){
                QTableWidgetItem* p = new QTableWidgetItem();
                p->setFlags(Qt::ItemIsSelectable|Qt::ItemIsEnabled);
                ui->fileList->setItem(row,k,p);
            }
            ui->fileList->item(row,1)->setText(dir.split("/").last());
            //ui->fileList->item(row,10)->setFlags(ui->fileList->item(row,10)->flags() | Qt::ItemIsEditable);
        }
    }

    parseFileName();
    changeTarget(ui->trgComboBox->currentIndex());
    parseChannelReport(newDir);
    parseAllChannelsReport();

}

void Analizer::resetView()
{
    if(PREVIEW){qDebug()<<"resetView()";}

    int quanti = ui->fileList->rowCount();
    for (int k=0;k<quanti;k++){
        ui->fileList->removeRow(0);
    }

    ui->fileList->clearContents();
    ui->fileList->setColumnWidth(0,20);
    currRow=-1;

}

void Analizer::changeTarget(int idx)
{
    if(PREVIEW){qDebug()<<"changeTarget("<<idx<<")";}
    int dist = ui->targetSpinBox->value();
    switch (idx) {
    case 0://IOLE
        dist = distjole;
        break;
    case 1://FABRIZIA
        dist = distfabrizia;
        break;
    case 2://DAVIDE
        dist = distdavide;
        break;
    case 3://VONGOLA
        dist = distvongola;
        break;
    case 4://PENNINA
        dist = distpennina;
        break;
    default://NO TARGET
        break;
    }

    vrmstart = ritaglia(dist, "s", MFSEARCHMARGIN);
    vrmend = ritaglia(dist, "e", MFSEARCHMARGIN);

    ui->targetSpinBox->setValue(dist);
    ui->startSpinBox->setValue(vrmstart);
    ui->endSpinBox->setValue(vrmend);

}

void Analizer::selectAntenna(QString antenn)
{
    if(antenn.length()>0){
        for(int i=0;i<ui->antennaComboBox->count();i++){
            if(ui->antennaComboBox->itemText(i) == antenn){
                ui->antennaComboBox->setCurrentIndex(i);
                break;
            }
        }
    }
}

int Analizer::ritaglia(int distance, QString type, int marg, double fs, QString chirp)
{
    if(distance==0) return 0;
    if(fs==0) fs=50;

    int vrm = (distance*fs/150)+(2*fs);

    QString pls = (chirp != "") ? chirp : chirpName;
    int l, pl;

    if(pls == ""){ pl = 7; }
    else{ pl = pls.left(pls.length()-1).toDouble(); }
    double div = 1/fs;
    l = pl/div;
    int e = (vrm*2)+marg;
    int s = ((vrm-l)*2)-marg;

    if(e<0) e = 0;
    if(s<0) s = 0;

    if(type=="s"){ return s; }
    else if(type=="e"){ return e; }

    return 0;
}

void Analizer::parseFileName()
{
    if(PREVIEW){qDebug() << "Analizer::parseFileName()";}
    QString direct = currDir.split("/").last();
    int len = ui->fileList->rowCount();
    for(int i=0;i<len; i++){
        QString file = ui->fileList->item(i,1)->text();
        QString type = file.right(4);
        if(type==".zip"){
            ui->fileList->item(i,0)->setText("zip");
            ui->fileList->item(i,0)->setBackground(QColor(164,64,0));
        }else if(type!=".txt"){
            ui->fileList->item(i,0)->setText("dir");
            ui->fileList->item(i,0)->setBackground(QColor(220,182,12));
        }else if(type==".txt"){
            //metto la checkbox
            QCheckBox *checkbox = new QCheckBox();
            checkbox->setChecked(true);
            ui->fileList->setCellWidget(i,0,checkbox);
        }

        QStringList splName = file.split("_");
        if(splName.length()<=3){
            continue;
        }

        //scrivo data e ora
        QString data = splName[2];
        QString ora = splName[3];
        QString giorno = data.left(2);
        QString mese = data.mid(2,2);
        QString anno = data.right(2);
        data = giorno+'/'+mese+'/'+anno;
        QString hh = ora.left(2);
        QString mm = ora.mid(2,2);
        QString ss = ora.right(2);
        ora = hh+':'+mm+':'+ss;

        ui->fileList->item(i,2)->setText(data+" "+ora);

        //int add = 0;
        QString fr, /*prf, dim, bff, fc,*/ pl, banda, dim;

        if(type==".txt"){
            //if(direct.split(("_")).length()<=7){continue;}
            int l = direct.split(("_")).length();
            //dim = (l>4) ? direct.split("_")[4] : "";
            fr = (l>5) ? direct.split("_")[5] : "";
            fr.remove(0,4);
            //if(splName.length()<=11){continue;}
            //prf = splName[11].left(splName[11].indexOf("."));
            //prf.remove(0,3);
            pl = (splName.length()>6) ? splName[6] : "";
            dim = (splName.length()>7) ? splName[7] : "";
            msps = (splName.length()>8) ? splName[8].toDouble() : 0;
//            if(splName.length()>10){
//                banda = (splName[10].split("r").length()>1) ? splName[10].split("r")[0] : "";
//            }
            banda = (splName.length()>10) ? splName[10].split("-")[0] : "";
        }else{
            //add = 1;
            //if(splName.length()<=7){continue;}
            int l = splName.length();
            //dim = (l>4) ? splName[4] : "";
            fr = (l>5) ? splName[5] : "";
            fr.remove(0,4);
            pl = (l>7) ? splName[7] : "";
            dim = (l>8) ? splName[8] : "";
            msps = (l>9) ? splName[9].toDouble() : 0;
            //if(splName.length()<=10+add){continue;}
            banda = (l>11) ? splName[11].split("-")[0] : "";
        }

        //ui->fileList->item(i,3)->setText(QString::number(channel(fr.toDouble()),'f',0)+" @"+fr+"MHz");
        ui->fileList->item(i,3)->setText(fr+"MHz @CH"+QString::number(channel(fr.toDouble()),'f',0));
        ui->fileList->item(i,4)->setText(pl+", "+banda+", "+dim+", "+QString::number(msps,'f',1)+"MSPS");
        if(pl.indexOf("N")==-1){
            chirpName = pl;
        }
    }

}

void Analizer::parseChirpFile(QString name)
{
    if(PREVIEW){qDebug()<<"Analizer::parseChirpFile("<<name<<")";}

    QStringList splitted = name.split("_");
    QString pulse_name = (splitted.length()>10) ? splitted[5]+"_"+splitted[6]+"_"+splitted[7]+"_"+splitted[8]+"_"+splitted[9]+"_"+splitted[10] : "";

    //                                                                                   metto sempre 50MSPS
    //QString pulse_name = (splitted.length()>10) ? splitted[5]+"_"+splitted[6]+"_"+splitted[7]+"_50_"+splitted[9]+"_"+splitted[10] : "";

    if(pulse_name == refChirpName){
        return;
    }

    QList<double> Itmp;
    QList<double> Qtmp;
    if(refChirp != nullptr && refChirpLen>0){ fftw_free(refChirp); }
    refChirpLen = 0;
    refChirpName = pulse_name;

    QFile pulsefileI("./impulsi_di_riferimento/"+pulse_name+"_mem_RIF_I.txt");
    QFile pulsefileQ("./impulsi_di_riferimento/"+pulse_name+"_mem_RIF_Q.txt");
    if(pulsefileI.exists() && pulsefileQ.exists()){
        QString line;
        //Parse I Ref File
        if (pulsefileI.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&pulsefileI);
            while (!stream.atEnd()){
                line = stream.readLine();
                refChirpLen+=1;
                unsigned int u = line.toUInt();
                u = u << 14;
                int u2 = *((int*)(&u));
                // u2 = u2/qPow(2,14);
                u2 = u2 >> 14;
                Itmp.append(u2);
            }
            pulsefileI.close();
        }

        //Parse Q Ref File
        if (pulsefileQ.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&pulsefileQ);
            while (!stream.atEnd()){
                line = stream.readLine();
                unsigned int u = line.toUInt();
                u = u << 14;
                int u2 = *((int*)(&u));
                //u2 = u2/qPow(2,14);
                u2 = u2 >> 14;
                Qtmp.append(u2);
            }
            pulsefileQ.close();
        }


    }else{
        qDebug()<<"Non ho trovato l'impulso "<<pulse_name<<" di riferimento"<<refChirpLen;
        return;
    }

    if(refChirpLen>0){
        if(PREVIEW){qDebug() <<"Alloco l'impulso di riferimento di lunghezza" << refChirpLen;}
        refChirp = (fftw_complex*) fftw_malloc(sizeof(fftw_complex) * (refChirpLen));
        for(int i=0;i<refChirpLen;i++){
            refChirp[i][0] = Itmp[i];
            refChirp[i][1] = Qtmp[i];
        }
    }

}

QString Analizer::unzipFile(QString path)
{
    if(PREVIEW){qDebug() << "Analizer::unzipFile("<<path<<")";}
    QDir d;
    QString unzippath = path.left(path.lastIndexOf("."));
    QString qunzippath = unzippath;

    if(path.length()){

        path.replace("/","\\");
        unzippath.replace("/","\\");

        d.mkdir("tmp");
        QFile::copy(":/7zip/7zip/7z.dll","tmp/7z.dll");
        QFile::copy(":/7zip/7zip/7z.exe","tmp/7z.exe");
        QFile::copy(":/7zip/7zip/7-zip.dll","tmp/7-zip.dll");
        QFile::copy(":/7zip/7zip/7-zip32.dll","tmp/7-zip32.dll");
        QProcess a(this);
        a.setProcessChannelMode(QProcess::MergedChannels);
        QString command;
        command+= "tmp/7z.exe e \""+path+"\" -o\""+unzippath+"\"";
        int retval = a.execute(command);

        if(retval != 0){
            qDebug() << "error unzipping";

        }else{
            qDebug() << "unzipped correctly";
            //elimino il file .zip
            QFile::remove(path);
        }
    }
    return qunzippath;
}

void Analizer::unzipAll(QString path)
{
    if(PREVIEW){qDebug() << "Analizer::unzipAll("<<path<<")";}
    QDir dir;
    dir.cd(path);
    QString direct = path.split("/").last();
    QStringList filters;
    filters.append("*.zip");
    QStringList l = dir.entryList(filters,QDir::NoFilter,QDir::Name);
    foreach(auto f,l){
        unzipFile(path+"/"+f);
    }

    openDirectory(path);

}

void Analizer::parseChannelReport(QString folder)
{
    if(PREVIEW){qDebug()<<"Analizer::parseChannelReport("<<folder<<")";}

    double vswr = parseVSWRFile(folder);
    if(vswr>0){
        for(int i=0;i<ui->fileList->rowCount(); i++){
            //scrivo VSWR in tabella
            ui->fileList->item(i,9)->setText(QString::number(vswr,'f',2));
        }
    }

    QFile txtfile(folder+REPFILE);
    if(txtfile.exists()){
        QString line;
        if (txtfile.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&txtfile);
            while (!stream.atEnd()){
                line = stream.readLine();
                if(line.left(4)=="DATI"){
                    continue;
                }
                QStringList ln = line.split(",");
                for(int i=0;i<ui->fileList->rowCount(); i++){
                    QString rowname = ui->fileList->item(i,1)->text();
                    if(ln[0]==rowname){
                        bool corr = (ln.length()>=8 && ln[7].toInt() == 1) ? true : false;
                        double ctr = (ln.length()>=9) ? ln[8].toDouble() : 0;
                        QString lobes = (ln.length()>=10) ? ln[9] : "";
                        QString rt60 = (ln.length()>=11) ? ln[10] : 0;
                        fillTable(i,ln[3].toDouble(),db(ln[1].toDouble()),ln[2].toDouble(),corr,ctr,lobes,rt60.toDouble());
                    }
                }
            }

            txtfile.close();

            //deseleziono le righe che non erano state elaborate
            for(int i=0;i<ui->fileList->rowCount(); i++){
                if(ui->fileList->item(i,1)->text().right(4)==".txt" && ui->fileList->item(i,6)->text().length()==0 && ui->fileList->item(i,5)->text().length()==0 && ui->fileList->item(i,8)->text().length()==0){
                    QCheckBox *checkbox = qobject_cast<QCheckBox *>(ui->fileList->cellWidget(i,0));
                    checkbox->setChecked(false);
                }
            }
        }
    }
}

double Analizer::parseVSWRFile(QString folder)
{
    if(PREVIEW){qDebug()<<"Analizer::parseVSWRFile("<<folder<<")";}
    QFile txtfile(folder+"/vswr.txt");
    QString txtvswr;
    double vswr = 0;
    if(txtfile.exists()){
        QString line;
        if (txtfile.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&txtfile);
            while (!stream.atEnd()){
                line = stream.readLine();
                if(line.indexOf("vswr")!=-1){
                    txtvswr = line.right(line.length() - line.indexOf("vswr") - 5);
                    continue;
                }
            }
            txtfile.close();
        }
    }
    if(txtvswr.length()>0){
        vswr = txtvswr.toDouble();
    }
    return vswr;
}

void Analizer::parseAllChannelsReport()
{
    if(PREVIEW){qDebug()<<"Analizer::parseAllChannelsReport()";}
    double vswr=0, level=0, span=0, bw3=0, center = 0, rt60 = 0;
    QString sidelobes = "";
    for(int i=0;i<ui->fileList->rowCount(); i++){
        vswr=0; level=0; span=0; bw3=0;
        QString RefDir = ui->fileList->item(i,1)->text();

        vswr = parseVSWRFile(currDir+"/"+RefDir);
        if(vswr>0){
            ui->fileList->item(i,9)->setText(QString::number(vswr,'f',2));
        }

        QFile repfile(currDir+"/"+RefDir+REPFILE);
        if(repfile.exists()){
            QString line;
            if (repfile.open(QIODevice::ReadOnly | QIODevice::Text)){
                QTextStream stream(&repfile);
                while (!stream.atEnd()){
                    line = stream.readLine();
                    if(line.left(4)=="DATI"){
                        QStringList datiriga = line.split("_");
                        if(datiriga.length()>9){
                            span = datiriga[7].toDouble();
                            level = datiriga[3].toDouble();
                            bw3 = datiriga[5].toDouble();
                            center = datiriga[2].toDouble();
                            if(datiriga.length()>15){
                                sidelobes = datiriga[15];
                            }
                            if(datiriga.length()>16){
                                rt60 = datiriga[16].toDouble();
                            }

                        }
                    }
                }
                repfile.close();
                if(level!=0 || span!=0 || bw3!=0){
                    fillTable(i,span,level,bw3,false,center,sidelobes,rt60);
                }
            }
        }
    }
}

QString Analizer::readReportSidelobes(QString cartella, QString file)
{
    if(PREVIEW){qDebug()<<"readReportSidelobes";}
    QFile txtfile(cartella+REPFILE);
    QString result = "";
    if(txtfile.exists()){
        QString line;
        if (txtfile.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&txtfile);
            while (!stream.atEnd()){
                line = stream.readLine();
                if(line.left(4)=="DATI"){
                    continue;
                }
                QStringList ln = line.split(",");
                if(ln.length()>=10 && ln[0]==file){
                    result = ln[9];
                }
            }
            txtfile.close();
        }
    }

    return result;
}

void Analizer::parseADC(QString fullpath, bool show, QString lobes)
{
    if(PREVIEW){qDebug()<<"parseADC"<<fullpath;}
    if(fullpath.right(4) != ".txt"){return;}

    QString name = fullpath.split("/").last();
    QFile file(fullpath);

    QString fullpathBin = fullpath;
    fullpathBin.chop(4);
    fullpathBin.append(".bin");
    //bool bin = false;
    QFile fileBin(fullpathBin);

    if(file.exists()){
        QList<QStringList> data;

        if (file.open(QIODevice::ReadOnly | QIODevice::Text)){
            QTextStream stream(&file);

            //INIZIALIZZIONE CONVERSIONE A FILE BINARIO
//            if (fileBin.open(QIODevice::WriteOnly)) {
//                bin = true;
//            }else{
//                qWarning() << "Non sono riuscito ad aprire il file binario >>"<<fullpathBin;
//            }
//            QDataStream binStream(&fileBin);

            while (!stream.atEnd()){
                QStringList list = stream.readLine().split(',');
                data.append(list);

                //CONVERSIONE A FILE BINARIO
//                if(bin){
//                    qint32 size = list.length();
//                    binStream << size;
//                    for (const QString &d : list) {
//                        qint16 value = d.toInt();
//                        binStream << value; // Scrivi il valore qint32 in formato binario
//                    }
//                }

            }
            //fileBin.close();

            file.close();
        }else{
            qWarning()<<"Non sono riuscito ad aprire il file >>"<<name;
            return;
        }

        //LETTURA FILE BINARIO
//        QList<QList<double>> dataBin;
//        if(fileBin.exists()){
//            if (fileBin.open(QIODevice::ReadOnly | QIODevice::Text)){
//                QDataStream  binStream(&fileBin);
//                while (!binStream.atEnd()) {
//                    qint32 fieldCount;
//                    binStream >> fieldCount;
//                    QList<double> tmp;
//                    for (int i = 0; i < fieldCount; ++i) {
//                        qint32 value;
//                        binStream >> value;
//                        tmp.append(value);
//                    }
//                    dataBin.append(tmp);
//                }
//            }
//        }

        //POPOLO I DATI DEL FILE DI RIFERIMENTO
        QString pls = (name.split("_").length()>6) ? name.split("_")[6] : "";
        double pl = (pls.length()>1) ? pls.left(pls.length()-1).toDouble() : 0;
        parseChirpFile(name);
        ILAFile* parsedFile = new ILAFile(data,refChirp,name,fullpath,vrmstart,vrmend,pl,refChirpLen,lobes);

        bool trovato = false;
        for(int i=0;i<files.length();i++){
            if(files[i]->directory == fullpath){
                delete files[i];
                files[i] = parsedFile;
                trovato = true;
            }
        }
        if(!trovato){
            files.append(parsedFile);
        }

        if(show){
            createFileView(parsedFile);
        }
    }
}

void Analizer::createFileView(ILAFile *file, bool save)
{

    if(PREVIEW){qDebug()<<"createFileView"<<save;}
    if(!save){
        FileView * fileview = new FileView(file,currDir+"/"+file->nome,nullptr);
        fileview->setWindowTitle("FileView - "+file->nome);
        fileview->raise();
        fileview->show();
    }

    if(file->compressed){
        CompressionView * compressionview = new CompressionView(file,nullptr,save);
        compressionview->setWindowTitle("CompressionView - "+file->nome);
        compressionview->raise();
        compressionview->show();
    }

}

void Analizer::createChannelView(Channel *ch)
{
    if(PREVIEW){qDebug()<<"Analizer::createChannelView(channel)";}
    ChannelView * channelview = new ChannelView(ch, nullptr);
    channelview->setWindowTitle("ChannelView - "+ch->directory);
    channelview->raise();
    channelview->show();

    if(ch->files[0]->compressed){
        createSidelobesView(ch);
    }

}

void Analizer::createSidelobesView(Channel *ch)
{
    if(PREVIEW){qDebug()<<"Analizer::createSidelobesView(channel)";}
    SidelobesView * sidelobesview = new SidelobesView(ch, nullptr);
    sidelobesview->setWindowTitle("SidelobesView - "+ch->directory);
    sidelobesview->raise();
    sidelobesview->show();
    connect(sidelobesview, SIGNAL(save(QString,QString)), this, SLOT(onSidelobesSaved(QString,QString)));

}

void Analizer::parseFilesInCurrDirectory()
{
    if(PREVIEW){qDebug()<<"Analizer::parseFilesInCurrDirectory()";}
    if(!parsing){
        lock();
        toParseRows.clear();

        for(int i=0;i<ui->fileList->rowCount();i++){
            if(ui->fileList->item(i,0)->text()!="zip" && ui->fileList->item(i,0)->text()!="dir"){
                QCheckBox *checkbox = qobject_cast<QCheckBox *>(ui->fileList->cellWidget(i,0));
                if(checkbox->isChecked()){
                    //riempio la lista dei file da parsare
                    toParseRows.append(ui->fileList->item(i,1)->text());
                }
            }
        }

        auto thr = QThread::create([&](){
            parseCurrStep1();
        });
        thr->start();
        connect(thr,&QThread::finished,this,[&](){
            parseCurrStep2();
        },Qt::QueuedConnection);
    }


}

void Analizer::parseCurrStep1()
{
    if(PREVIEW){qDebug()<<"Analizer::parseCurrStep1()";}

    parsedFiles = 0;
    totalFiles = countFilesRecursively(currDir);

    parseFilesInOneDirectories(currDir,toParseRows);
}

void Analizer::parseCurrStep2()
{
    if(PREVIEW){qDebug()<<"Analizer::parseCurrStep2()";}
    unlock();

    if(forceStop){
        forceStop = false;
        return;
    }

    parseChannelReport(currDir);
    if(currCh!=nullptr){
        createChannelView(currCh);
    }
}

void Analizer::parseFilesInOneDirectories(QString cartella, QStringList checklist)
{
    if(PREVIEW){qDebug()<<"Analizer::parseFilesInOneDirectories("<<cartella<<")";}
    parsing = true;
    QDir dir;
    dir.cd(cartella);
    QStringList filters;
    filters.append("*ADC*.txt");
    QStringList l = dir.entryList(filters,QDir::NoFilter,QDir::Name);
    chirpName = (cartella.split("/").last().split("_").length()>7) ? cartella.split("/").last().split("_")[7] : "";
    changeTarget(ui->trgComboBox->currentIndex());
    QList<ILAFile*> fs;
    foreach(QString file,l){

        if(forceStop)
            return;

        bool checked = true;
        if(checklist.length()>0){
            checked = false;
            for(int i=0;i<checklist.length();i++){
                if(checklist[i]==file){
                    checked = true;
                }
            }
        }
        if(checked){
            ILAFile* parsedFile = getFile(cartella+"/"+file);
            //currFile = getFile(cartella+"/"+file);
            if(parsedFile==nullptr){
                QString lobes = readReportSidelobes(cartella,file);
                //lobes = (lobes.length()>0) ? lobes : "";
                parseADC(cartella+"/"+file,false,lobes);
                parsedFile = getFile(cartella+"/"+file);
            }
            if(!parsedFile->corrupted || parsedFile->mainbang){
                fs.append(parsedFile);
            }
        }
        parsedFiles += 1;
    }

    if(fs.length()>0){
        double vswr = parseVSWRFile(cartella);
        Channel *ch = new Channel(fs,cartella,vswr,tolleranza, riferimento);
        channels.append(ch);
        currCh = ch;
    }else{
        currCh = nullptr;
    }

    parsing = false;

}

void Analizer::parseAllStep1()
{
    if(PREVIEW){qDebug()<<"Analizer::parseAllStep1()";}
    QStringList all_dirs;
    QDirIterator directories(currDir, QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot, QDirIterator::NoIteratorFlags);
    while(directories.hasNext()){
        directories.next();
        all_dirs << directories.filePath();
    }
    foreach(QString cartella, all_dirs){
        QFile repfile(cartella+REPFILE);
        if(!repfile.exists()){
            totalFiles += countFilesRecursively(cartella);
        }
    }
    foreach(QString cartella, all_dirs){
        QFile repfile(cartella+REPFILE);
        if(!repfile.exists()){

            if(forceStop)
                return;

            //devo leggere i file
            parseFilesInOneDirectories(cartella);
        }
    }
}

void Analizer::parseAllStep2()
{
    if(PREVIEW){qDebug()<<"Analizer::parseAllStep2()";}
    summ.clear();
    parseAllChannelsReport();    
    unlock();

    double sp = 0;
    currCh = nullptr;

    if(forceStop){
        forceStop = false;
        return;
    }

    if(channels.length()>0){
        foreach(Channel *ch, channels){
            if(ch->span > sp){
                //trova il canale con span maggiore
                sp = ch->span;
                currCh = ch;
            }
        }
    }

    if(firstime && sp!=0 && currCh!=nullptr){
        //creo in automatico la pagina per controllare i lobi
        createSidelobesView(currCh);
    }else{
        firstime=false;
        for(int i=0;i<ui->fileList->rowCount();i++){
            QString d = currDir+"/"+ui->fileList->item(i,1)->text();
            int freq = ui->fileList->item(i,3)->text().left(4).toInt();
            QString chp = ui->fileList->item(i,4)->text().split(",")[0]+","+ui->fileList->item(i,4)->text().split(",")[1];
            double sp = ui->fileList->item(i,5)->text().left(ui->fileList->item(i,5)->text().length()-1).toDouble();
            double lev = ui->fileList->item(i,6)->text().toDouble();
            double ros = ui->fileList->item(i,9)->text().toDouble();
            double bw = ui->fileList->item(i,8)->text().left(ui->fileList->item(i,8)->text().length()-1).toDouble();
            double center = ui->fileList->item(i,7)->text().left(ui->fileList->item(i,7)->text().length()-1).toDouble();
            QString sides = ui->fileList->item(i,10)->text();
            int mainbang = ui->fileList->item(i,11)->text().left(3).toInt();
            if(freq>0 && lev>0){
                ChannelReport *r = new ChannelReport(d,chp,freq,sp,lev,ros,bw,center,sides,mainbang);
                summ.append(r);
            }
        }
        if(summ.length()>0){
            findnsave(summ);
            //CREO L'OGGETTO PER STAMPARE IL TDR
            //------------------------------

            QString dt = ui->fileList->item(0,2)->text();
            QString gg = dt.split(" ")[0].split("/")[0];
            QString mm = dt.split(" ")[0].split("/")[1];
            QString yy = dt.split(" ")[0].split("/")[2];
            QString hh = dt.split(" ")[1].split(":")[0];
            QString min = dt.split(" ")[1].split(":")[1];
            QString ss = dt.split(" ")[1].split(":")[2];

            QString datetime = "20"+yy+mm+gg+"_"+hh+min+ss;
            QString target = ui->trgComboBox->currentText();
            QString antenna = ui->antennaComboBox->currentText();

            ReportView * report = new ReportView(summ, currDir, antenna, riferimento, tolleranza, datetime, target, mainbangRef, nullptr);
            report->setWindowTitle("ReportView - "+currDir);
            report->raise();
            report->show();
        }
    }
}

void Analizer::parseFilesInAllDirectories()
{
    if(PREVIEW){qDebug()<<"Analizer::parseFilesInAllDirectories()";}
    if(!parsing){
        lock();
        //printReport = false;
        auto thr = QThread::create([&](){
                    parseAllStep1();
                });
        thr->start();
        connect(thr,&QThread::finished,this,[&](){
            parseAllStep2();
        },Qt::QueuedConnection);
    }
}

void Analizer::fillTable(int row, double span, double level, double bw3, bool corrupted, double center, QString sides, double desat)
{
    if(PREVIEW){qDebug()<<"Analizer::fillTable()";}
    ui->fileList->item(row,6)->setText(QString::number(invdb(level),'f',0));
    ui->fileList->item(row,5)->setText(QString::number(span,'f',3)+"°");
    ui->fileList->item(row,8)->setText(QString::number(bw3,'f',3)+"°");
    ui->fileList->item(row,7)->setText(QString::number(center,'f',3)+"°");
    ui->fileList->item(row,10)->setText(sides);
    ui->fileList->item(row,11)->setText(QString::number(desat,'f',0)+" m");
    if(corrupted){
        ui->fileList->item(row,1)->setForeground(QColor(175,15,15));
        if(ui->fileList->item(row,1)->text().right(4)==".txt"){
            QCheckBox *checkbox = qobject_cast<QCheckBox *>(ui->fileList->cellWidget(row,0));
            checkbox->setChecked(false);
        }
    }
    checkResults();
}

void Analizer::checkResults()
{
    if(PREVIEW){qDebug()<<"Analizer::checkResults()";}
    for(int i=0;i < ui->fileList->rowCount();i++){
        //VSWR
        double vswr = ui->fileList->item(i,9)->text().toDouble();
        if(vswr>0){
            if(vswr >= VSWRNO){
                ui->fileList->item(i,9)->setBackground(QColor(225,95,95)); //"no";
            }else if(vswr >= VSWRRIS){
                ui->fileList->item(i,9)->setBackground(QColor(225,225,95)); //"riserva";
            }else{
                ui->fileList->item(i,9)->setBackground(QColor(95,225,95)); //"ok"
            }
        }else{
            ui->fileList->item(i,9)->setBackground(QColor(255,255,255)); //default
        }

        //BeamWidth -3dB
        double bw3 = ui->fileList->item(i,8)->text().left(ui->fileList->item(i,8)->text().length()-1).toDouble();
        if(riferimento>0 && bw3>0){
            if(bw3>=(riferimento+(tolleranza*2))){
                ui->fileList->item(i,8)->setBackground(QColor(225,95,95)); //"no"
            }else if(bw3>=(riferimento+(tolleranza))){
                ui->fileList->item(i,8)->setBackground(QColor(225,225,95)); //"riserva"
            }else{
                ui->fileList->item(i,8)->setBackground(QColor(95,225,95)); //"ok"
            }
        }else{
            ui->fileList->item(i,8)->setBackground(QColor(255,255,255)); //default
        }

        //Sidelobes
        QString lobes =  ui->fileList->item(i,10)->text();
        if(lobes == "ok"){
            ui->fileList->item(i,10)->setBackground(QColor(95,225,95)); //"ok"
        }else if(lobes == "no"){
            ui->fileList->item(i,10)->setBackground(QColor(225,95,95)); //"no"
        }else{
            ui->fileList->item(i,10)->setBackground(QColor(255,255,255)); //default
        }

        //Mainbang
        int mainbang = ui->fileList->item(i,11)->text().split(" ")[0].toUInt();
        if(mainbang>0 && mainbangRef>0 && mainbang>mainbangRef){
            ui->fileList->item(i,11)->setBackground(QColor(225,225,95)); //"riserva"
        }else{
            ui->fileList->item(i,11)->setBackground(QColor(255,255,255)); //"default"
        }
    }
}

void Analizer::switchOperation()
{
    if(PREVIEW){qDebug()<<"Analizer::switchOperation()";}
    qDebug()<<"FORCE STOP"<<forceStop;
    int sw = 0;
    for(int i=0;i<ui->fileList->rowCount();i++){
        QString type = ui->fileList->item(i,1)->text().right(4);
        if(type==".zip" && (sw==0 || sw==1)){
            sw = 1;
        }else if(type==".txt" && (sw==0 || sw==2)){
            sw = 2;
        }else if(type!=".zip" && type!=".txt" && (sw==0 || sw==3)){
            sw = 3;
        }else{
            sw = -1;
        }
    }

    switch (sw) {
    case 1://unzippo tutto e leggo tutto
        unzipAll(currDir);
        parseFilesInAllDirectories();
        break;
    case 2://leggo tutto i TXT
        parseFilesInCurrDirectory();
        break;
    case 3://leggo tutte le directory
        parseFilesInAllDirectories();
        break;
    case -1:
    default:
        qDebug() << "switchOperation :: No action avaible.";
        break;
    }
}

ILAFile *Analizer::getFile(QString directory)
{
    if(PREVIEW){qDebug() << "Analizer::getFile("<<directory<<")";}
    ILAFile *f = nullptr;
    for(int i=0;i<files.length();i++){
        if(files[i]->directory == directory){
            f = files[i];
        }
    }
    return f;
}

void Analizer::findnsave(QList<ChannelReport *> lcr)
{
    if(PREVIEW){qDebug() << "Analizer::findnsave()";}

    QString cartella = "";
    double max = 0;
    //trovo il modo a campo largo migliore
    foreach(ChannelReport* cr, lcr){
        if(cr->span >= 3 && cr->level > max){
            cartella = cr->directory;
            max = cr->level;
        }
    }

    if(max==0){//se non ho trovato nessuno
        foreach(ChannelReport* cr, lcr){
            if(cr->level > max){
                cartella = cr->directory;
                max = cr->level;
            }
        }
    }

    //se ho trovato una cartella
    if(cartella!=""){
        QString txtdir = "";
        double txtmax = 0;

        QFile txtfile(cartella+REPFILE);
        if(txtfile.exists()){
            QString line;
            if (txtfile.open(QIODevice::ReadOnly | QIODevice::Text)){
                QTextStream stream(&txtfile);
                while (!stream.atEnd()){
                    line = stream.readLine();
                    if(line.left(4)=="DATI"){
                        continue;
                    }
                    QStringList ln = line.split(",");
                    if(ln.length()>1 && ln[1].toDouble() > txtmax){
                        txtdir = ln[0];
                        txtmax = ln[1].toDouble();
                    }
                }
                txtfile.close();
            }
        }
        if(txtdir!=""){
            saveScreenshot(cartella+"/"+txtdir);
        }
    }
}

void Analizer::saveScreenshot(QString myfile)
{
    if(PREVIEW){qDebug() << "Analizer::saveScreenshot("<< myfile<<")";}

    QStringList splName = myfile.split("/").last().split("_");
    QString pl = (splName.length()>6) ? splName[6] : "";
    vrmstart = ritaglia(ui->targetSpinBox->value(), "s", MFSEARCHMARGIN, 0, pl);
    vrmend = ritaglia(ui->targetSpinBox->value(), "e", MFSEARCHMARGIN, 0, pl);
    ui->startSpinBox->setValue(vrmstart);
    ui->endSpinBox->setValue(vrmend);

    ILAFile* file = getFile(myfile);
    if(file == nullptr){
        parseADC(myfile, false);
        file = getFile(myfile);
    }

    createFileView(file,true);

}

void Analizer::lock()
{
    if(PREVIEW){qDebug() << "Analizer::lock()";}
    locked = true;
    forceStop = false;
    parsedFiles = 0;
    //totalFiles = countFilesRecursively(currDir);
    totalFiles = 0;

    ui->progressBar->show();
    ui->cancelButton->show();

    progressTimer = new QTimer(this);
    QObject::connect(progressTimer, &QTimer::timeout,this, [=]() {
        //if(ui->progressBar->value()==100){ui->progressBar->setValue(0);}
        //ui->progressBar->setValue(ui->progressBar->value()+1);
        ui->progressBar->setValue(double(parsedFiles) / double(totalFiles) * 100);
    });
    progressTimer->start(50);

    ui->dirButton->setEnabled(false);
    ui->backButton->setEnabled(false);
    ui->antennaComboBox->setEnabled(false);
    ui->summaryButton->setEnabled(false);
    ui->exportButton->setEnabled(false);
    ui->trgComboBox->setEnabled(false);

    ui->targetSpinBox->setEnabled(false);
    ui->startSpinBox->setEnabled(false);
    ui->endSpinBox->setEnabled(false);
}

void Analizer::unlock()
{
    if(PREVIEW){qDebug() << "Analizer::unlock()";}

    ui->progressBar->hide();
    ui->cancelButton->hide();

    if(progressTimer!=nullptr){
        ui->progressBar->setValue(0);
        progressTimer->stop();
    }
    ui->dirButton->setEnabled(true);
    ui->backButton->setEnabled(true);
    ui->antennaComboBox->setEnabled(true);
    ui->summaryButton->setEnabled(true);
    ui->exportButton->setEnabled(true);
    ui->trgComboBox->setEnabled(true);

    if(ui->trgComboBox->currentIndex()==5){
        ui->targetSpinBox->setEnabled(true);
        ui->startSpinBox->setEnabled(true);
        ui->endSpinBox->setEnabled(true);
    }

    locked = false;
    parsing = false;
}

void Analizer::clearMemory()
{
    if(PREVIEW){qDebug() << "Analizer::clearMemory()";}
    foreach(ILAFile* file, files){
        if(file){
            delete file;
        }
    }
    foreach(Channel* ch, channels){
        if(ch){
            delete ch;
        }
    }
    currCh = nullptr;
    files.clear();
    channels.clear();
}

int Analizer::countFilesRecursively(const QString &folderPath)
{
    int fileCount = 0;
    QDirIterator it(folderPath,
                    QDir::Files | QDir::NoSymLinks,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        ++fileCount;
    }
    return fileCount;
}

void Analizer::on_dirButton_clicked()
{
    if(PREVIEW){qDebug()<<"Analizer::on_dirButton_clicked("<<currDir<<")";}
    QString currPath = currDir;
    //controllo se ho già selezionato una directory
    if(!currPath.length()){
        currPath = QDir::currentPath();
    }

    QString newFolder = QFileDialog::getExistingDirectory(this,"CHANGE FOLDER",currPath);
    if (newFolder.length()){
        openDirectory(newFolder);
    }
}

void Analizer::on_targetSpinBox_valueChanged(int arg1)
{
    if(PREVIEW){qDebug()<<"Analizer::on_targetSpinBox_valueChanged()";}
    vrmstart = ritaglia(arg1, "s", MFSEARCHMARGIN);
    vrmend = ritaglia(arg1, "e", MFSEARCHMARGIN);

    ui->startSpinBox->setValue(vrmstart);
    ui->endSpinBox->setValue(vrmend);
}

void Analizer::on_endSpinBox_valueChanged(int arg1)
{
    vrmend = arg1;
}

void Analizer::on_startSpinBox_valueChanged(int arg1)
{
    vrmstart = arg1;
}

void Analizer::on_backButton_clicked()
{
    if(currDir.split("/").length()>1){
        QString newdir = currDir;
        newdir.remove(newdir.lastIndexOf("/"), currDir.length());
        if(newdir=="C:"){newdir = "C:/";}
        openDirectory(newdir);
    }
}

void Analizer::on_trgComboBox_currentIndexChanged(int index)
{
    if(PREVIEW){qDebug()<<"Analizer::on_trgComboBox_currentIndexChanged()";}
    if(index<5){
        ui->targetSpinBox->setEnabled(false);
        ui->startSpinBox->setEnabled(false);
        ui->endSpinBox->setEnabled(false);
    }else{
        ui->targetSpinBox->setEnabled(true);
        ui->startSpinBox->setEnabled(true);
        ui->endSpinBox->setEnabled(true);
    }
    changeTarget(index);
    clearMemory();
}

void Analizer::on_fileList_cellDoubleClicked(int row, int)
{
    if(PREVIEW){qDebug()<<"Analizer::on_fileList_cellDoubleClicked()";}
    if(locked){
        return;
    }

    currRow = row;
    QString name = ui->fileList->item(row,1)->text();
    QString lobes = ui->fileList->item(row,10)->text();
    //lobes = (lobes.length()>0) ? lobes : "";

    if(name.right(4)==".zip"){
        QString unzippath = unzipFile(currDir+"/"+name);
        openDirectory(unzippath);
        return;
    }else if(name.right(4)==".txt"){
        parseADC(currDir+"/"+name,true,lobes);
        ILAFile *parsedFile = getFile(currDir+"/"+name);
        fillTable(currRow, parsedFile->span, parsedFile->level(),
                  parsedFile->beamWidth3(), parsedFile->corrupted,
                  parsedFile->center(),lobes,parsedFile->rt60);
        return;
    }else{
        openDirectory(currDir+"/"+name);
    }
}

void Analizer::on_summaryButton_clicked()
{
    switchOperation();
}

void Analizer::on_exportButton_clicked()
{
    if(PREVIEW){qDebug()<<"Analizer::on_exportButton_clicked()";}
    QFile file(currDir+"/table.txt");
    if(file.exists()){
        file.remove();
    }
    file.open(QIODevice::ReadWrite | QIODevice::Text);
    QTextStream stream(&file);
    int l = ui->fileList->rowCount();
    int k = ui->fileList->columnCount();

    for(int i=0; i<l; i++){
        for(int j=1; j<k; j++){
            stream << ui->fileList->item(i,j)->text() << "\t" ;
        }
        stream << "\n";
    }
    file.close();

    //Apro il file
    QProcess::startDetached("notepad.exe",{currDir+"/table.txt"});
}

void Analizer::on_antennaComboBox_currentIndexChanged(int a)
{
    if(PREVIEW){qDebug()<<"Analizer::on_antennaComboBox_currentIndexChanged()";}
    antenna = antenne[a][0];
    riferimento = antenne[a].length()>1 ? antenne[a][1].toDouble() : 0;
    tolleranza = antenne[a].length()>2 ? antenne[a][2].toDouble() : 0;
    mainbangRef = antenne[a].length()>3 ? antenne[a][3].toInt() : 0;
    checkResults();
}

void Analizer::readDirectory(QString dir)
{
    if(PREVIEW){qDebug() << "Analizer::readDirectory("<<dir<<","<<parsing<<")";}
    if(!parsing){
        unzipAll(dir);
        firstime = true;
        parseFilesInAllDirectories();
    }
}

void Analizer::onSidelobesSaved(QString cartella,QString risultato)
{
    if(PREVIEW){qDebug() << "Analizer::onSidelobesSaved("<<cartella<<","<<risultato<<")";}
    if(currDir==cartella){
        parseChannelReport(cartella);
    }else if(cartella.left(cartella.lastIndexOf("/")) == currDir){
        if(firstime){
            if(risultato == "no"){
                //apro un altro SidelobesView
                double sp = 0;
                currCh = nullptr;
                foreach(Channel *ch, channels){
                    if(ch->span > sp && ch->checkSidelobes() != "no"){
                        sp = ch->span;
                        currCh = ch;
                    }
                }
                if(sp!=0 && currCh!=nullptr){
                    createSidelobesView(currCh);
                }else{
                    firstime = false;
                    parseAllStep2();
                }
            }else{
                firstime = false;
                parseAllStep2();
            }
        }

        parseAllChannelsReport();

    }
}

void Analizer::on_cancelButton_clicked()
{
    forceStop = true;
}

