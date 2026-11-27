#include "channelreport.h"

ChannelReport::ChannelReport(QString dir, QString crp, int fr, double sp, double lev, double ros, double bw, double ctr, QString sides, int bang)
{
    directory = dir;
    chirp = crp;
    frequency = fr;
    span = sp;
    level = lev;
    vswr = ros;
    bw3 = bw;
    center = ctr;
    sidelobes = sides;
    mainbang = bang;
}
