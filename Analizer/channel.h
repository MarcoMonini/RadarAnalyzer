#ifndef CHANNEL_H
#define CHANNEL_H

#include "ilafile.h"
#include <QObject>

class Channel : public QObject
{
    Q_OBJECT
public:
    explicit Channel(QList<ILAFile *> files, QString dir, double ros=0, double tol=0, double ref=0, QObject *parent = nullptr);
    ~Channel();
    QList<ILAFile *> files;
    QString directory;
    int frequency;
    QString chirp;
    //QString sidelobes;
    double bw3;
    double bw6;
    double bw10;
    double bw20;
    double vswr;
    double mag;
    double levud;    
    double noise;
    double span;
    double center;
    double rt60;
    QList<double> arrbw3;
    //QList<double> arrbw6;
    //QList<double> arrbw10;
    //QList<double> arrbw20;
    QList<double> arrmag;
    //QList<double> arrlevud;
    QList<double> arrnoise;
    //QList<double> arrrt60;
    QString text;
    double tolleranza;
    double riferimento;
    //QString checkResult(double bw, double vr, bool lobi);
    QString checkSidelobes();
    void writeReport();
    ChartView* bw3View();
    ChartView* snView();


};

#endif // CHANNEL_H
