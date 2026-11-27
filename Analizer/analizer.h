#ifndef ANALIZER_H
#define ANALIZER_H

#include <QWidget>
#include "channel.h"
#include "fftw3.h"
#include "ilafile.h"
#include "channelreport.h"

namespace Ui {
class Analizer;
}

class Analizer : public QWidget
{
    Q_OBJECT

public:
    explicit Analizer(QWidget *parent   = nullptr,
                      QString directory = "",
                      QString target    = "",
                      QString antenna   = ""
            );
    ~Analizer();
    void automaticStart(QString directory,QString target, QString antenna);


private slots:
    void on_dirButton_clicked();
    void on_endSpinBox_valueChanged(int arg1);
    void on_startSpinBox_valueChanged(int arg1);
    void on_backButton_clicked();
    void on_trgComboBox_currentIndexChanged(int index);
    void on_fileList_cellDoubleClicked(int row, int column);
    void on_summaryButton_clicked();
    void on_exportButton_clicked();
    void on_antennaComboBox_currentIndexChanged(int index);
    //void on_fileList_cellChanged(int row, int column);
    void readDirectory(QString);
    void onSidelobesSaved(QString, QString);
    void on_targetSpinBox_valueChanged(int arg1);
    //void on_fileList_customContextMenuRequested(const QPoint &pos);

    void on_cancelButton_clicked();

private:
    Ui::Analizer *ui;
    QString chirpName;
    double msps;
    int vrmstart;
    int vrmend;
    QList<QStringList> antenne;
    fftw_complex *refChirp;
    int refChirpLen;
    QString refChirpName;
    int currRow;
    //ILAFile *currFile;
    QList<ILAFile *> files;
    Channel *currCh;
    QList<Channel *> channels;
    QString antenna;
    double riferimento;
    double tolleranza;
    int mainbangRef;
    QList<ChannelReport*> summ;
    QStringList toParseRows;
    bool editing;
    bool firstime;
    bool parsing;
    QTimer *progressTimer;
    bool locked;
    int totalFiles;
    int parsedFiles;
    bool forceStop;

    QString currDir;
    void openDirectory(QString);
    void resetView();
    void changeTarget(int);
    void selectAntenna(QString);
    int ritaglia(int, QString, int, double fs = 50, QString chirp = "");
    void parseFileName();
    void parseChirpFile(QString);
    QString unzipFile(QString);
    void unzipAll(QString);
    void parseChannelReport(QString);
    double parseVSWRFile(QString);
    void parseAllChannelsReport();
    QString readReportSidelobes(QString, QString);
    int channel(int freq){ return (freq-9315)/20; }
    void parseADC(QString,bool,QString lobes = "");
    void createFileView(ILAFile*, bool save = false);
    void createChannelView(Channel*);
    void createSidelobesView(Channel*);
    void parseFilesInCurrDirectory();
    void parseCurrStep1();
    void parseCurrStep2();
    void parseFilesInAllDirectories();
    void parseAllStep1();
    void parseAllStep2();
    void parseFilesInOneDirectories(QString, QStringList = {});
    void fillTable(int row, double span = 0, double level = 0, double bw3 = 0, bool corrupted = false, double center = 0, QString sides = "", double desat = 0);
    //void updateReport(QString dir, QString val);
    void checkResults();
    void switchOperation();
    ILAFile *getFile(QString directory);
    void findnsave(QList<ChannelReport*>);
    void saveScreenshot(QString);
    void lock();
    void unlock();
    void clearMemory();
    int countFilesRecursively(const QString &folderPath);
    // int calcVRM(int distanza_metri, double fs);;
};

#endif // ANALIZER_H
