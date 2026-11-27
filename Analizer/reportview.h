#ifndef REPORTVIEW_H
#define REPORTVIEW_H

#include <QDate>
#include <QJsonDocument>
#include <QJsonObject>
#include <QWidget>
#include "channelreport.h"
#include "chartview.h"

namespace Ui {
class ReportView;
}

class ReportView : public QWidget
{
    Q_OBJECT

public:
    explicit ReportView(QList<ChannelReport*> summary,
                        QString dir = "",
                        QString mod_antenna = "",
                        double ref = 0,
                        double tol = 0,
                        QString dtm = "",
                        QString target = "",
                        int mainbangRef = 0,
                        QWidget *parent = nullptr);
    ~ReportView();

private:
    QList<ChannelReport*> canali;
    QString directory;

    struct Info {
        QString modello;
        QString guida;
        QString partNumber;
        QString serialNumber;
        QString bersaglio;
        QString operatore;
        QString tipologia;
        QString numero;
        QString note;
    };

    struct Modo{
        int chP0, chP1, chP2, desaturazione;
        double bw3chP0, bw3chP1, bw3chP2, peso;
        QString risultato;
    };

    Info info;
    QJsonObject serialize(const Info &obj);
    Info deserialize(const QJsonObject &jsonObj);
    void writeToFile(const Info &obj, const QString &filename);
    Info readFromFile(const QString &filename);

    double squint;
    double riferimento;
    double tolleranza;
    int desaturationRef;
    QString datetime;
    ChartView* chartView1;
    ChartView* chartView2;
    ChartView* chartView3;
    ChartView* chartView4;
    QList<ChannelReport*> sortByFrequency(QList<ChannelReport*>);
    QList<ChannelReport*> setInformations(QList<ChannelReport*>);
    QList<ChannelReport*> sortByDesaturation(QList<ChannelReport*>);
    QList<Modo> sortByDesaturation(QList<Modo>);
    ChartView* BW3View(QList<ChannelReport*>);
    ChartView* MAGView(QList<ChannelReport*>);
    ChartView* VSWRView(QList<ChannelReport*>);
    ChartView* MainbangView(QList<ChannelReport*>);
    ChartView* SQUITView();
    void saveScreenshot();
    void saveTDR();
    QString checkResult(double bw3, double vswr, QString lobi, int desaturation = 0, int P = 1 );
    QString checkBW(double bw);
    QString checkVSWR(double vswr);
    QString checkLobes(QString lobi);
    QString checkDesat(int mainbang);
    QString checkModo(QList<ChannelReport*> chs, int chP0, int chP1, int chP2);
    QString ssrConfigurationTable(QList<ChannelReport*>);
    QString getBackgroung(QString result);
    QString getHeader(QString gg, QString mm, QString yyyy, QString finalRes, QString resBack, int numPage);

    // int findChP1(int);
    // int findChP2(int);


private:
    Ui::ReportView *ui;
};

#endif // REPORTVIEW_H
