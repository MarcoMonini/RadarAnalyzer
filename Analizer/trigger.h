#ifndef TRIGGER_H
#define TRIGGER_H

#include "fftw3.h"
#include "chartview.h"
#include <math.h>
#include <complex>
#include <QtMath>
#include <QObject>
#include <QLineSeries>
#include <QDebug>

#define RESOLUTION      4096
#define PREVIEW         false
#define REPFILE         "/riepilogo.txt"
#define GUIDAFILE       "/guida.txt"
#define VSWRRIS         1.32
#define VSWRNO          1.38
#define STARTRT60       90
#define ENDRT60         400
#define CISIZE          5
#define MFSEARCHMARGIN  300
#define MFCUTMARGIN     50

class Trigger : public QObject
{
    Q_OBJECT

public:
    explicit Trigger(QStringList riga,
                     fftw_complex *ref_pulse,
                     int vrmstart = 0, int vrmend = 0, int ref_pulse_l = 0,
                     int match = 0, double fs = 0
                     );
    ~Trigger();

    QList<double> MFI, MFQ, M, FFTM, ICM;
    double num, msps, noise, bias, meanMag, maxFFT, noiseFFT;
    int indexMaxFFT;
    int matching_point;
    int adcmax, adcmin;
    void maxFFTfind();
    void ritagliaFFTM(int,int);
    QtCharts::QLineSeries* adc();
    ChartView* IQMChartView();
    ChartView* FastFFTView();
    int length(){ return M.length(); }

private:
    QList<int> ritaglioADC;
    int vrmstart;
    int vrmend;
    //std::complex<double> rifasa(std::complex<double> z, int grad);
    void pulseCompression(fftw_complex*, int, QList<double>&,QList<double>&);
    void calcolaNoise();
    QList<double> remezI(QList<double> I, int numTaps);
    QList<double> remezQ(QList<double> Q, int numTaps);
    //int iqmmax, iqmmin;
};

double db(double val);
double invdb(double db);
double media(QList<double> arr);
double mediana(QList<QString> arr);
double mediana(QList<double> arr);
double modulo(double a, double b);
QStringList deleteElementsfromList(QStringList arr, int l, int r);
void deleteElementsfromList(const QList<double> &input, QList<double> &output, int l, int r);
void deleteElementsfromList(const QList<int> &input, QList<int> &output, int l, int r);
std::complex<double> complexProduct(std::complex<double> z, std::complex<double> w);
void complexProduct(fftw_complex *arr1, fftw_complex *arr2, int len, fftw_complex *out);
QList<double> lFilter(QList<double>& signal, QList<double>& coeffs);

#endif // TRIGGER_H
