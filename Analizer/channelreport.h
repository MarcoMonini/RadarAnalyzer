#ifndef CHANNELREPORT_H
#define CHANNELREPORT_H
#include <QWidget>
#include <QDebug>

class ChannelReport
{
public:
    ChannelReport(QString dir = "", QString crp = "", int fr = 0, double sp = 0, double lev = 0, double ros = 0, double bw = 0, double ctr = 0, QString sides = "", int bang = 0);
    QString directory;
    QString chirp;
    int frequency;
    double span;
    double level;
    double vswr;
    double bw3;
    double center;
    QString sidelobes;
    int mainbang;
};

#endif // CHANNELREPORT_H
