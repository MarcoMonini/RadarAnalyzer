#ifndef ILAFILE_H
#define ILAFILE_H

#include <QObject>
#include "trigger.h"
#include "fftw3.h"

class ILAFile : public QObject
{
    Q_OBJECT
public:
    explicit ILAFile(QList<QStringList> data,
                     fftw_complex *pulse,
                     QString nome = "",
                     QString dir = "",
                     int vrmstart = 0,
                     int vrmend = 0,
                     //double resolution = 4096,
                     double pulse_length = 0,
                     int ref_pulse_l = 0,
                     QString lobes = "");
    ~ILAFile();

    QString nome;
    QList<Trigger *> triggers;
    int triggerX;
    int triggerXFFT;
    QString directory;
    int pulseLength;
    double bias;
    double noise;
    double noiseFFT;
    double offset;
    double span;
    double bw3;
    double bw6;
    double bw10;
    double bw20;
    double bw3C;
    double bw6C;
    double bw10C;
    double bw20C;
    double rt60;
    int prf;
    int vrmstart;
    int vrmend;
    bool corrupted;
    bool compressed;
    bool mainbang;
    QString sidelobes;
    QList<double> interpole;
    QList<double> interpoleFFT;
    QList<double> curvaRT60;
    QList<double> smoothedCurvaRT60;
    double rt60limit;
    int length(){ return triggers.length(); };
    double calculateBeamWidth(double, double);
    double calculateBeamWidthFFT(double, double);
    double calculateRT60();
    QList<double> coherentIntegration(fftw_complex*, int, int);
    double beamWidth3();
    double beamWidth6();
    double beamWidth10();
    double beamWidth20();
    double maxMag();
    double level();
    double levelC();
    double clutter();
    double center(){ return interpole[0]*360/(RESOLUTION*4); }
    double centerFFT(){ return interpoleFFT[0]*360/(RESOLUTION*4); }
    ChartView* ADCView();
    ChartView* MAGView();
    // ChartView* FastFFTView(int);
    ChartView* SlowFFTView(int);
    ChartView* ShowRT60();

    //QWidget* map3D();

};

QList<double> interpolazione(double x, double y, double yi, double ye, double tdelta);
QList<double> linspace(double start, double end, int num);
QList<double> mediaMobile(fftw_complex* arr, int window_size, int len);
QList<double> fftShift(QList<double> data);

#endif // ILAFILE_H
