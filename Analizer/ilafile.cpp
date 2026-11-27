#include "ilafile.h"
#include "chart.h"
#include <QValueAxis>
#include <QSplineSeries>

#include <QtDataVisualization/Q3DSurface>
#include <QtDataVisualization/QSurfaceDataArray>
#include <QtDataVisualization/QSurfaceDataProxy>
#include <QtDataVisualization/QHeightMapSurfaceDataProxy>
#include <QtDataVisualization/QSurface3DSeries>
#include <QtDataVisualization/QValue3DAxis>
#include <QtDataVisualization/Q3DTheme>

ILAFile::ILAFile(QList<QStringList> data,
                 fftw_complex *pulse,
                 QString nm,
                 QString dir,
                 int start,
                 int end,
                 double pulse_length,
                 int ref_pulse_l,
                 QString lobes)
{
    //if(PREVIEW){
    qDebug() << "new ILAFile::ILAFile("<<nm<<")";
    //}
    interpole = {0,0}; interpoleFFT = {0,0}; triggerX = 0; triggerXFFT = 0; prf=0;
    corrupted = false; mainbang = false; compressed = false;
    nome = nm; sidelobes = lobes;
    vrmstart = start; vrmend = end;
    bw3 = 0.0; bw6 = 0.0; bw10 = 0.0; bw20 = 0.0;
    bw3C = 0.0; bw6C = 0.0; bw10C = 0.0; bw20C = 0.0;
    noise = 0.0; noiseFFT = 0.0;
    bias = 0.0; span = 0.0; offset = 0.0;
    rt60 = 0.0; rt60limit = 0;
    QString correlatore = "0";  //E/0/1: correlatore esteso
                                //N: correlatore non esteso
                                //P: correlatore parzialmente esteso


    double msps = 0;
    int dim = 0;

    directory = dir;

    compressed = (ref_pulse_l > 0) ? true : false;
    if(nome.split("_").length()>6){
        mainbang = (nome.split("_")[6] == "50N") ? true : false;
        if(mainbang){
            vrmstart = 0;
            vrmend = 0;
        }
    }
    if(nome.split("_").length()>11){
        QString sprf = nome.split("_")[11].left(nome.split("_")[11].indexOf("."));
        sprf.remove(0,3);
        prf = sprf.toInt();
        if(nome.split("_")[10].split("-").length()>1){
            correlatore = nome.split("_")[10].split("-")[1].at(4);
        }
        msps = nome.split("_")[8].toDouble();
        QString dimS = nome.split("_")[7];
        dimS.chop(1);
        dim = dimS.toInt() * 1024;
    }

    int match = 0;
    if(vrmstart!=0){
        if(correlatore=="N"){
            match = (vrmstart*msps/100)+(pulse_length*msps);
        }else if(correlatore=="P"){
            match = (vrmstart*msps/100)+(pulse_length*msps)+1000;
        }else if(correlatore=="z" || correlatore=="Z"){
            match = (vrmstart*msps/100)+(1.7*(pulse_length*msps));
        }else{
            match = (vrmstart*msps/100)+(2*(pulse_length*msps));
        }
        if(match>dim){
            match -= dim;
        }
    }

    if(PREVIEW){qDebug()<< "ILAFile::vrmstart"<<vrmstart<<"\n"
                << "ILAFile::vrmend"<<vrmend<<"\n"
                << "ILAFile::compressed"<<compressed<<"\n"
                << "ILAFile::mainbang"<<mainbang<<"\n"
                << "ILAFile::correlatore"<<correlatore<<"\n"
                << "ILAFile::match"<<match<<"\n"
                << "ILAFile::msps"<<msps<<"\n"
                << "ILAFile::prf"<<prf<<"\n"
                << "ILAFile::dim"<<dim;
    }


    QList<double> arrBias;
    QList<double> arrNoise;
    QList<double> arrNoiseFFT;
    double prevnum = 0;
    if(PREVIEW){qDebug() << "Parsing file.";}
    foreach(QStringList rig, data){
        Trigger *trigger = new Trigger(rig, pulse,vrmstart,vrmend,ref_pulse_l,match,msps);
        if(trigger->length() != 0){
            if(trigger->num == prevnum){
                trigger->num = trigger->num+0.5;
            }
            triggers.append(trigger);
            arrNoise.append(trigger->noise);
            arrBias.append(trigger->bias);
            arrNoiseFFT.append(trigger->noiseFFT);
            prevnum = trigger->num;
        }
    }

    if(!triggers.length()){
        return;
    }
    int leng = (vrmstart < vrmend) ? (((vrmend - vrmstart)/2)-1) : (triggers[0]->M.length()-1);
    double med = 0;

    if(!mainbang && 0){
        if(PREVIEW){qDebug() << "Interference Filter 1"<<leng<<triggers.length()<<triggers[0]->M.length();}
        for(int i=0;i < leng;i++){
            for(int j=1; j < triggers.length() - 1;j++){
                if((triggers[j]->M[i] > triggers[j-1]->M[i]) && (triggers[j]->M[i] > triggers[j+1]->M[i])){
                    med = (triggers[j-1]->M[i]+triggers[j+1]->M[i])/2;
                    triggers[j]->M[i] = med;
                }
            }
        }
        for(int j=0; j < triggers.length();j++){
            triggers[j]->meanMag = mediana(triggers[j]->M);
        }
    }

    noise = mediana(arrNoise);
    noiseFFT = mediana(arrNoiseFFT);
    bias = mediana(arrBias);

    // Controllo se il file è corrotto
    if(triggers.length() < 63){
        qDebug() << "FILE IS CORRUPTED.";
        triggerX = ((triggers.length()/2)-1);
        triggerXFFT = ((triggers.length()/2)-1);
        corrupted = true;
        return;
    }

    rt60 = (mainbang) ? calculateRT60() : 0;

    if(PREVIEW){qDebug() << "Finding the best triggers.";}
    double maxM=0;
    double fftMaxM=0;
    for(int i=0; i<triggers.length();i++){
        if(triggers[i]->meanMag > maxM){
            maxM = triggers[i]->meanMag;
            triggerX = i;
        }
        if(triggers[i]->maxFFT > fftMaxM){
            triggerXFFT = i;
            fftMaxM = triggers[i]->maxFFT;
        }
    }

    if(match>0){
        match = match - (triggers[triggerXFFT]->FFTM.length()/2) + triggers[triggerXFFT]->indexMaxFFT;
    }

    //if(vrmstart!=0 && vrmend!=0){
        for(int i=0;i<triggers.length();i++){
            if(triggers[i]->FFTM.length()>0 ){
                if(vrmstart!=0 && vrmend!=0){
                    triggers[i]->ritagliaFFTM(triggers[triggerXFFT]->indexMaxFFT, MFCUTMARGIN);
                }
//                if(i!=triggerXFFT){
//                    triggers[i]->maxFFTfind();
//                }
            }
        }
    //}

    triggers[triggerXFFT]->maxFFTfind();

    for(int i=0;i<triggers.length();i++){
        if(triggers[i]->FFTM.length()>0){
            triggers[i]->indexMaxFFT = triggers[triggerXFFT]->indexMaxFFT;
            triggers[i]->maxFFT = triggers[i]->FFTM[triggers[i]->indexMaxFFT];
            triggers[i]->matching_point = match;
        }
    }

    //PSEDO FILTRO DI KALMAN
    if(PREVIEW){qDebug() << "Kalman Filter.";}
    double nt = triggers.last()->num - triggers.first()->num;
    double passo = nt/(triggers.length()-1);
    double fr = triggers.first()->num;
    double numero = fr;
    for(int i=0;i<triggers.length();i++){
        numero = fr+(i*passo);
        triggers[i]->num = numero;
    }

    //INTEGRAZIONE COERENTE
    if(PREVIEW){qDebug() << "Coherent Integration.";}
    //Upgrade: eseguire l'integrazione coerente solo sulla fetta di video che viene visualizzata
    int idx = triggers[triggerXFFT]->indexMaxFFT;
    int mfiLen = triggers[triggerXFFT]->MFI.length();
    if(mfiLen>0){
        QList<double> t_I, t_Q;
        fftw_complex* IQ = fftw_alloc_complex(triggers.length());

        for(int j=0;j<triggers.length();j++){
            if(triggers[j]->MFI.length()>idx){
                IQ[j][0] = triggers[j]->MFI[idx];
                IQ[j][1] = triggers[j]->MFQ[idx];
            }
        }
        QList<double> ic = coherentIntegration(IQ, triggers.length(), CISIZE);
        for(int j=0;j<triggers.length();j++){
            triggers[j]->ICM.append(ic[j]);
        }
        fftw_free(IQ);
    }

    //pulisco IQ per salvare memoria
    for(int j=0;j<triggers.length();j++){
        triggers[j]->MFI.clear();
        triggers[j]->MFQ.clear();
    }

    if(PREVIEW){qDebug() << "Calculating Span.";}
    double res = RESOLUTION*4;
    //double spanetto = 360/res;
    double num = triggers.last()->num - triggers.first()->num;
    double tdelta = num/triggers.length();
    span = num*360/res;
    num = num/2;

    if(!mainbang){
        if(PREVIEW){qDebug() << "Interpoling."<<triggerX<<triggers.length();}
        if(triggerX>0 && triggerX<triggers.length()-1){
            interpole = interpolazione(triggers[triggerX]->num,
                                       triggers[triggerX]->meanMag,
                                       triggers[triggerX-1]->meanMag,
                                       triggers[triggerX+1]->meanMag,
                                       tdelta);
        }else{
            interpole.append(triggers[triggerX]->num);
            interpole.append(triggers[triggerX]->meanMag);
        }

        if(PREVIEW){qDebug() << "Interpoling Matched Filter."<<triggerXFFT;}
        if(triggerXFFT>0 && triggerXFFT<triggers.length()-1){
            interpoleFFT = interpolazione(triggers[triggerXFFT]->num,
                                          triggers[triggerXFFT]->FFTM[triggers[triggerXFFT]->indexMaxFFT],
                                          triggers[triggerXFFT-1]->FFTM[triggers[triggerXFFT]->indexMaxFFT],
                                          triggers[triggerXFFT+1]->FFTM[triggers[triggerXFFT]->indexMaxFFT],
                                          tdelta);
        }else{
            interpole.append(triggers[triggerXFFT]->num);
            if(triggers[triggerXFFT]->FFTM.length() > 0){
                interpole.append(triggers[triggerXFFT]->FFTM[triggers[triggerXFFT]->indexMaxFFT]);
            }
        }

        if(interpole[0]==0){
            offset = 0;
        }else{
            if(PREVIEW){qDebug() << "Calculating Offset.";}
            offset = (interpole[0] - triggers.first()->num - num ) * 360/res;
        }

        if(PREVIEW){ qDebug() << "Calculating Beamwidth.";}
        bw3 = calculateBeamWidth(3,RESOLUTION);
        bw6 = calculateBeamWidth(6,RESOLUTION);
        bw10 = calculateBeamWidth(10,RESOLUTION);
        bw20 = calculateBeamWidth(20,RESOLUTION);
        if(PREVIEW){qDebug() << "Calculating compressed Beamwidth.";}
        if(compressed){
            bw3C = calculateBeamWidthFFT(3,RESOLUTION);
            bw6C = calculateBeamWidthFFT(6,RESOLUTION);
            bw10C = calculateBeamWidthFFT(10,RESOLUTION);
            bw20C = calculateBeamWidthFFT(20,RESOLUTION);
        }else{
            bw3C = 0;
            bw6C = 0;
            bw10C = 0;
            bw20C = 0;
        }
    }

    if(compressed){
        if(bw3C<0.1){
            corrupted = true;
        }
    }else{
        if(bw3<0.1){
            corrupted = true;
        }
    }

    if(PREVIEW){qDebug() << "File done.";}

}

ILAFile::~ILAFile()
{
    foreach(Trigger* trigg, triggers){
        delete trigg;
    }
    triggers.clear();
}

double ILAFile::calculateBeamWidth(double db, double resolution)
{
    double xi=0,xe=0;
    double x1,y1,x2,y2,m,q,dblv;
    resolution = resolution*4;
    double spanetto = 360/resolution;

    if(interpole[0]==0){
        return 0;
    }

    dblv = (interpole[1]/2) - db;
    int i=triggerX;
    while( i>=0 && (triggers[i]->meanMag/2)>dblv ){ i--; }
    int j=triggerX;
    while(j<triggers.length() && (triggers[j]->meanMag/2)>dblv ){ j++; }

    if(i==-1 || j==triggers.length()){ return 0; }

    x1 = triggers[i]->num;
    y1 = triggers[i]->meanMag/2;
    x2 = triggers[i+1]->num;
    y2 = triggers[i+1]->meanMag/2;
    m = (y1-y2)/(x1-x2);
    q = ((x1*y2)-(x2*y1))/(x1-x2);
    if(m==0){ xi = x1; }
    else{ xi = (dblv/m) - (q/m); }

    x1 = triggers[j-1]->num;
    y1 = triggers[j-1]->meanMag/2;
    x2 = triggers[j]->num;
    y2 = triggers[j]->meanMag/2;
    m = (y1-y2)/(x1-x2);
    q = ((x1*y2)-(x2*y1))/(x1-x2);
    if(m==0){ xe = x2; }
    else{ xe= (dblv/m) - (q/m); }

    double span = xe-xi;
    double bw = span*spanetto;

    return bw;
}

double ILAFile::calculateBeamWidthFFT(double db, double resolution)
{
    double xi=0,xe=0;
    double x1,y1,x2,y2,m,q,dblv;
    resolution = resolution*4;
    double spanetto = 360/resolution;

    if(interpoleFFT[0]==0){
        return 0;
    }

    dblv = (interpoleFFT[1]/2) - db;
    int idx = triggers[triggerXFFT]->indexMaxFFT;
    int i=triggerXFFT;
    while( i>=0 && (triggers[i]->FFTM[idx]/2)>dblv ){ i--; }
    int j=triggerXFFT;
    while( j<triggers.length() && (triggers[j]->FFTM[idx]/2)>dblv ){ j++; }

    if(i==-1 || j==triggers.length()){ return 0; }

    x1 = triggers[i]->num; y1 = triggers[i]->FFTM[idx]/2;
    x2 = triggers[i+1]->num; y2 = triggers[i+1]->FFTM[idx]/2;
    m = (y1-y2)/(x1-x2);
    q = ((x1*y2)-(x2*y1))/(x1-x2);
    if(m==0){ xi = x1; }
    else{ xi = (dblv/m) - (q/m); }

    x1 = triggers[j-1]->num; y1 = triggers[j-1]->FFTM[idx]/2;
    x2 = triggers[j]->num; y2 = triggers[j]->FFTM[idx]/2;
    m = (y1-y2)/(x1-x2);
    q = ((x1*y2)-(x2*y1))/(x1-x2);
    if(m==0){ xe = x2; }
    else{ xe = (dblv/m) - (q/m); }

    double span = xe-xi;
    double bw = span*spanetto;
    return bw;
}

QList<double> applyIIRFilter(QList<double> data,  double zpolo)
{
    QList<double> filteredData;
    filteredData.append(data[0]);

    for(int n=1;n<data.length();n++){
        double xn = (zpolo*filteredData[n-1])+((1-zpolo)*data[n]);
        filteredData.append(xn);
    }
    return filteredData;
}

double ILAFile::calculateRT60()
{
    if(PREVIEW){qDebug() << "Calcutating mainbang desaturation.";}
    int maxLength = ENDRT60;

    for(int i=0;i<triggers.length();i++){ //controlla se i trigger hanno abbastanza campioni
        maxLength = (triggers[i]->M.length() < maxLength ) ? triggers[i]->M.length() : maxLength;
    }

    if(maxLength){
        QList<double> arrN;
        for(int j=0;j<triggers.length();j++){
            QList<double> arrNtrg;
            for(int n=triggers[j]->M.length()-400;n<triggers[j]->M.length();n++){
                arrNtrg.append(triggers[j]->M[n]);
            }
            arrN.append(mediana(arrNtrg));
        }
        rt60limit = mediana(arrN)+16.5;
        for(int i=STARTRT60;i<maxLength;i++){
            QList<double> arrVal;
            for(int j=0;j<triggers.length();j++){
                arrVal.append(triggers[j]->M[i]);
            }
            curvaRT60.append(mediana(arrVal));
        }
    }else{
        return 0;
    }

    double beta = qPow(std::exp(1.0),-1.0/6);
    //applico il filtro IIR
    smoothedCurvaRT60 = applyIIRFilter(curvaRT60, beta);
    QList<double> smoothedReverse;
    //inverto l'array e riapplico il filtro IIR
    for(int n = smoothedCurvaRT60.length()-1 ;n>=0;n--){
        smoothedReverse.append(smoothedCurvaRT60[n]);
    }
    smoothedCurvaRT60 = applyIIRFilter(smoothedReverse, beta);
    smoothedReverse.clear();
    //reinverto l'array
    for(int n = smoothedCurvaRT60.length()-1 ;n>=0;n--){
        smoothedReverse.append(smoothedCurvaRT60[n]);
    }
    smoothedCurvaRT60 = smoothedReverse;

    int n = 0;
    for(n = 0; n<smoothedCurvaRT60.length();n++){
        if(smoothedCurvaRT60[n] < rt60limit) break;
    }

    return n*3;
}

QList<double> linspace(double start, double end, int num)
{
    QList<double> result;
    if (num == 0) return result;
    if (num == 1) {
        result.append(start);
        return result;
    }
    double step = (end - start) / (num - 1);
    for (int i = 0; i < num; ++i) {
        result.append(start + i * step);
    }
    return result;
}
QList<double> mediaMobile(fftw_complex* arr, int window_size, int len)
{
    int start = window_size / 2;
    int end = len - start - 1;
    QList<double> result = {};
    // copia l'inizio e la fine dell'array
    for (int i = 0; i < start; i++) {
        result.append(modulo(arr[i][0],arr[i][1]));
    }
    for(int i = start; i < end; i++){
        // std::complex<double> sum(0.0, 0.0);
        double sumI = 0;
        double sumQ = 0;
        for (int j = 0; j < window_size; j++) {
            sumI += arr[i - start + j][0];
            sumQ += arr[i - start + j][1];
            // sum += std::complex<double>(arr[i - start + j][0],arr[i - start + j][1]);
        }
        sumI = sumI / double(window_size);
        sumQ = sumQ / double(window_size);
        //std::complex<double> val = sum / static_cast<double>(window_size);
        result.append(modulo(sumI,sumQ));
    }
    for(int i = end; i < len; i++){
        result.append(modulo(arr[i][0],arr[i][1]));
    }

    return result;
}
QList<double> fftShift(QList<double> data) {
    int N = data.length();
    QList<double> shiftedData;
    for (int i = 0; i < N; ++i) {
        shiftedData.append(0);
    }
    int halfN = N / 2;
    // Esegui lo shift
    for (int i = 0; i < N; ++i) {
        int shiftedIndex = (i + halfN) % N;
        shiftedData[shiftedIndex] = data[i];
    }
    return shiftedData;
}

QList<double> ILAFile::coherentIntegration(fftw_complex *_in, int len, int window_size)
{
    if(PREVIEW){qDebug()<<"ESEGUO L'INTEGRAZIONE COERENTE";}
    QList<double> integrato = {};
    fftw_plan p;
    fftw_complex* _out = fftw_alloc_complex(len);
    if(PREVIEW){qDebug()<< "exec doppler...";}
    p = fftw_plan_dft_1d(len, _in, _out, FFTW_FORWARD, FFTW_ESTIMATE);
    fftw_execute(p);
//    for(int i=0;i<len;i++){
//        _out[i][0] = _out[i][0]/len;
//        _out[i][1] = _out[i][1]/len;
//    }
    QList<double> frequenze_doppler = linspace(-1.0 * prf / 2, 1.0 * prf / 2, len);
    QList<double> _out_modulo;
    for(int i=0; i<len; i++){
        double mod = modulo(_out[i][0],_out[i][1]);
        _out_modulo.append(mod);
    }
    _out_modulo = fftShift(_out_modulo);
    //trovo il punto di massimo
    double max = 0;
    int idx = 0;
    for(int i=0; i<len; i++){
        double mod = _out_modulo[i];
        if(mod>max){
            max = mod;
            idx = i;
        }
    }
    double Fd = frequenze_doppler[idx];
    //double Fc = 50.0e6;
    // Calcola il fattore esponenziale complesso

    //std::complex<double> exponent = std::exp(std::complex<double>(0, -2.0 * M_PI * Fd / prf));
    fftw_complex* rifasato = fftw_alloc_complex(len);
    if(PREVIEW){qDebug()<< "rifaso...";}
    for(int i=0; i<len; i++){
        std::complex<double> value(_in[i][0], _in[i][1]);
        //double Fd = i*prf/len;
        std::complex<double> exponent = std::exp(std::complex<double>(0, -2.0 * M_PI * Fd * i / prf));
        std::complex<double> result = complexProduct(value, exponent);

        rifasato[i][0] = result.real();
        rifasato[i][1] = result.imag();
    }

    //media mobile
    if(PREVIEW){qDebug()<< "media mobile...";}
    integrato = mediaMobile(rifasato, window_size, len);

    //fftw_free(_out);
    fftw_free(rifasato);
    //fftw_destroy_plan(p);
    fftw_cleanup();

    return integrato;
}

ChartView *ILAFile::ADCView()
{
    if(PREVIEW){qDebug()<< "ADCView";}
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(9);
    asseY->setTickCount(3);
    asseX->setLabelFormat("%i");
    asseY->setLabelFormat("%i");
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    double maxVal = 0; //valore più alto
    double minVal = 0; //valore più basso
    Trigger* trigger;
    for(int i=0; i<triggers.length();i++){
        // if(i%2==0){ //uno ogni due per alleggerire il grafico
            trigger = triggers[i];
            QtCharts::QLineSeries* series = trigger->adc();
            chart->addSeries(series);
            series->attachAxis(asseX);
            series->attachAxis(asseY);
            if(trigger->adcmax>maxVal){maxVal = trigger->adcmax;}
            if(trigger->adcmin<minVal){minVal = trigger->adcmin;}

        // }
    }

    asseY->setRange(minVal,maxVal);
    chart->legend()->hide();
    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *ILAFile::MAGView()
{
    if(PREVIEW){qDebug()<< "MAGView";}
    //GRAFICO MAGNITUDO
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    //asseX->setLabelFormat("%i");
    asseX->setTickCount(9);
    asseY->setTickCount(7);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *serie = new QtCharts::QLineSeries(); //MAG
    QtCharts::QLineSeries *serie2 = new QtCharts::QLineSeries(); //NOISE
    QtCharts::QLineSeries *serie3 = new QtCharts::QLineSeries(); //MAX
    QtCharts::QLineSeries *serie4 = new QtCharts::QLineSeries(); //-3dB
    QtCharts::QLineSeries *serie6 = new QtCharts::QLineSeries(); //OFFSET
    QtCharts::QLineSeries *serie7 = new QtCharts::QLineSeries(); //-20dB
    QtCharts::QLineSeries *serie8 = new QtCharts::QLineSeries(); //-6dB
    QtCharts::QLineSeries *serie9 = new QtCharts::QLineSeries(); //-10dB

    int triggerI = triggers.first()->num;
    int triggerL = triggers.last()->num;
    double meanmag = triggers[triggerX]->meanMag/2;

    serie2->append(triggerI,noise/2);
    serie2->append(triggerL,noise/2);

    serie3->append(triggerI,meanmag);
    serie3->append(triggerL,meanmag);

    serie4->append(triggerI,meanmag-3);
    serie4->append(triggerL,meanmag-3);

    serie7->append(triggerI,meanmag-20);
    serie7->append(triggerL,meanmag-20);

    serie8->append(triggerI,meanmag-6);
    serie8->append(triggerL,meanmag-6);

    serie9->append(triggerI,meanmag-10);
    serie9->append(triggerL,meanmag-10);

    serie6->append(interpole[0],0);
    serie6->append(interpole[0],45);

    for(int i=0;i<triggers.length();i++){
        Trigger *trigger = triggers[i];
        serie->append(trigger->num,trigger->meanMag/2);
    }

    int e = (int)((meanmag/2)+1.5);
    e = (e > 35) ? e : 35;
    asseX->setTitleText("Trigger");
    asseY->setTitleText("dB/2");
    asseY->setRange(0,e);

    serie->setName("MAG");
    serie->setColor(QColor(10, 10, 10));
    serie->setPointsVisible(true);
    chart->addSeries(serie);
    serie->attachAxis(asseX);
    serie->attachAxis(asseY);

    serie3->setName("Max");
    serie3->setColor(QColor(22, 22, 242));;
    chart->addSeries(serie3);
    serie3->attachAxis(asseX);
    serie3->attachAxis(asseY);

    serie6->setName("Center");
    serie6->setColor(QColor(22, 22, 242));
    chart->addSeries(serie6);
    serie6->attachAxis(asseX);
    serie6->attachAxis(asseY);

    serie4->setName("-3db");
    serie4->setColor(QColor(45, 195, 195));
    chart->addSeries(serie4);
    serie4->attachAxis(asseX);
    serie4->attachAxis(asseY);

    serie8->setName("-6db");
    serie8->setColor(QColor(195, 45, 195));
    chart->addSeries(serie8);
    serie8->attachAxis(asseX);
    serie8->attachAxis(asseY);

    serie9->setName("-10db");
    serie9->setColor(QColor(45, 195, 45));
    chart->addSeries(serie9);
    serie9->attachAxis(asseX);
    serie9->attachAxis(asseY);

    serie7->setName("-20db");
    serie7->setColor(QColor(195, 195, 45));
    chart->addSeries(serie7);
    serie7->attachAxis(asseX);
    serie7->attachAxis(asseY);

    serie2->setName("Clutter ("+QString::number(noise/2,'f',1)+" dB)");
    serie2->setColor(QColor(222,22,22));
    chart->addSeries(serie2);
    serie2->attachAxis(asseX);
    serie2->attachAxis(asseY);


    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *ILAFile::SlowFFTView(int distance)
{
    if(PREVIEW){qDebug()<<"*ILAFile::SlowFFTView("<<distance<<")";}
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(7);
    asseY->setTickCount(9);
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries *serie = new QtCharts::QLineSeries(); //MAG

    //QtCharts::QSplineSeries *serieIC3 = new QtCharts::QSplineSeries(); //IC window size 3
    QtCharts::QSplineSeries *serieIC5 = new QtCharts::QSplineSeries(); //IC window size 5
    //QtCharts::QSplineSeries *serieIC7 = new QtCharts::QSplineSeries(); //IC window size 7
    QtCharts::QLineSeries *serie0 = new QtCharts::QLineSeries(); //Max
    QtCharts::QLineSeries *serie3 = new QtCharts::QLineSeries(); //-3dB
    QtCharts::QLineSeries *serie20 = new QtCharts::QLineSeries(); //-20dB
    QtCharts::QLineSeries *serie25 = new QtCharts::QLineSeries(); //-25dB
    QtCharts::QLineSeries *serie27 = new QtCharts::QLineSeries(); //-27dB
    QtCharts::QLineSeries *serieN = new QtCharts::QLineSeries(); //noise
    QtCharts::QLineSeries *serieC = new QtCharts::QLineSeries(); //center

    int triggerI = -100;
    int triggerL = 100;
    double fftmax = interpoleFFT[1] / 2;
    double num = interpoleFFT[0];
    double enc = RESOLUTION*4;
    double res = 360/enc;

    //double ic3max = triggers[triggerXFFT]->ICM3[0] / 2;
    double ic5max = (triggers[triggerXFFT]->ICM.length()) ? triggers[triggerXFFT]->ICM[0] / 2 : 0;
    //double ic7max = triggers[triggerXFFT]->ICM7[0] / 2;
    int idx = distance;
    // int idx = triggers[triggerXFFT]->indexMaxFFT;

    serieC->append(0,0);
    serieC->append(0,-200);

    serie0->append(triggerI,0);
    serie0->append(triggerL,0);
    serie3->append(triggerI,-3);
    serie3->append(triggerL,-3);
    serie20->append(triggerI,-20);
    serie20->append(triggerL,-20);
    serie25->append(triggerI,-25);
    serie25->append(triggerL,-25);
    serie27->append(triggerI,-27);
    serie27->append(triggerL,-27);
    serieN->append(triggerI,(noiseFFT/2)-fftmax);
    serieN->append(triggerL,(noiseFFT/2)-fftmax);

    for(int i=0;i<triggers.length();i++){
        double diff = triggers[i]->num - num;
        double ang = diff*res;
        if(triggers[i]->FFTM.length()){ serie->append(ang,(triggers[i]->FFTM[idx]/2)-fftmax); }
        if(triggers[i]->ICM.length()){ serieIC5->append(ang,(triggers[i]->ICM[0]/2)-ic5max); }
    }

    asseX->setTitleText("Trigger [°]");
    asseY->setTitleText("dB/2");

    QPen pen = serieIC5->pen();
    pen.setWidth(3);
    pen.setColor(QColor(181, 181, 181));
    //serieIC5->setColor(QColor(145, 145, 145));
    serieIC5->setPen(pen);
    serieIC5->setName("Coherent Integration [dB]");
    chart->addSeries(serieIC5);
    serieIC5->attachAxis(asseX);
    serieIC5->attachAxis(asseY);
    //serieIC5->setPointsVisible(true);

    serie->setName("Slow-Time Compressed Level [dB]");
    serie->setColor(QColor(10, 10, 10));
    chart->addSeries(serie);
    serie->attachAxis(asseX);
    serie->attachAxis(asseY);
    serie->setPointsVisible(true);

//    serieIC3->setName("Coherent Integration [dB]");
//    serieIC3->setColor(QColor(75, 45, 45));
//    chart->addSeries(serieIC3);
//    serieIC3->attachAxis(asseX);
//    serieIC3->attachAxis(asseY);
//    serieIC3->setPointsVisible(true);

//    serieIC7->setName("Coherent Integration [dB]");
//    serieIC7->setColor(QColor(225, 45, 45));
//    chart->addSeries(serieIC7);
//    serieIC7->attachAxis(asseX);
//    serieIC7->attachAxis(asseY);
//    serieIC7->setPointsVisible(true);

    serieC->setName("Center");
    serieC->setColor(QColor(22, 22, 242));
    chart->addSeries(serieC);
    serieC->attachAxis(asseX);
    serieC->attachAxis(asseY);

    serie0->setName("Max");
    serie0->setColor(QColor(22, 22, 242));
    chart->addSeries(serie0);
    serie0->attachAxis(asseX);
    serie0->attachAxis(asseY);

    serie3->setName("-3dB");
    serie3->setColor(QColor(45, 195, 45));
    chart->addSeries(serie3);
    serie3->attachAxis(asseX);
    serie3->attachAxis(asseY);

    serie20->setName("-20dB");
    serie20->setColor(QColor(45, 195, 195));
    chart->addSeries(serie20);
    serie20->attachAxis(asseX);
    serie20->attachAxis(asseY);

    serie25->setName("-25dB");
    serie25->setColor(QColor(195, 45, 195));
    chart->addSeries(serie25);
    serie25->attachAxis(asseX);
    serie25->attachAxis(asseY);

    serie27->setName("-27dB");
    serie27->setColor(QColor(45, 135, 45));
    chart->addSeries(serie27);
    serie27->attachAxis(asseX);
    serie27->attachAxis(asseY);

    serieN->setName("Clutter");
    serieN->setColor(QColor(195, 45, 45));
    chart->addSeries(serieN);
    serieN->attachAxis(asseX);
    serieN->attachAxis(asseY);

    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

ChartView *ILAFile::ShowRT60()
{
    if(PREVIEW){qDebug()<< "ShowRT60";}
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    asseX->setTickCount(9);
    asseY->setTickCount(3);
    asseX->setLabelFormat("%i");
    asseY->setLabelFormat("%i");
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    QtCharts::QLineSeries* series = new QtCharts::QLineSeries();
    QtCharts::QLineSeries* smoothSeries = new QtCharts::QLineSeries();


    for(int i=0; i<curvaRT60.length();i++){
        series->append(i,curvaRT60[i]);
    }

    for(int i=0; i<smoothedCurvaRT60.length();i++){
        smoothSeries->append(i,smoothedCurvaRT60[i]);
    }

    chart->addSeries(series);
    series->attachAxis(asseX);
    series->attachAxis(asseY);

    chart->addSeries(smoothSeries);
    smoothSeries->attachAxis(asseX);
    smoothSeries->attachAxis(asseY);

    QtCharts::QLineSeries* medianaserie = new QtCharts::QLineSeries();
    medianaserie->append(0,rt60limit);
    medianaserie->append(curvaRT60.length(),rt60limit);
    chart->addSeries(medianaserie);
    medianaserie->attachAxis(asseX);
    medianaserie->attachAxis(asseY);

    QtCharts::QLineSeries* mediana10serie = new QtCharts::QLineSeries();
    mediana10serie->append(0,rt60limit-16.5);
    mediana10serie->append(curvaRT60.length(),rt60limit-16.5);
    chart->addSeries(mediana10serie);
    mediana10serie->attachAxis(asseX);
    mediana10serie->attachAxis(asseY);

    QtCharts::QLineSeries* rtseries = new QtCharts::QLineSeries();
    rtseries->append(rt60/3,0);
    rtseries->append(rt60/3,100);
    chart->addSeries(rtseries);
    rtseries->attachAxis(asseX);
    rtseries->attachAxis(asseY);

    chart->legend()->hide();
    ChartView *view = new ChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);

    return view;
}

QList<double> interpolazione(double x, double y, double yi, double ye, double delta){

    QList<double> vertice;
    double vx = x-(delta*(ye-yi)/(2*(ye-2*y+yi)));
    double vy = y-(((ye-yi)*(ye-yi))/(8*(ye-2*y+yi)));
    vertice.append(vx);
    vertice.append(vy);

    return vertice;
}

double ILAFile::beamWidth3()
{
    if(compressed){
        return bw3C;
    }else{
        return bw3;
    }
}

double ILAFile::beamWidth6()
{
    if(compressed){
        return bw6C;
    }else{
        return bw6;
    }
}

double ILAFile::beamWidth10()
{
    if(compressed){
        return bw10C;
    }else{
        return bw10;
    }
}

double ILAFile::beamWidth20()
{
    if(compressed){
        return bw20C;
    }else{
        return bw20;
    }
}

double ILAFile::level()
{
    if(interpole.length()>0){
        return interpole[1];
    }else{
        return 1;
    }

}

double ILAFile::levelC()
{
    if(interpoleFFT.length()>0){
        return interpoleFFT[1];
    }else{
        return 1;
    }
}

double ILAFile::maxMag(){

    if(compressed){
        if(interpoleFFT.length()>0){
            return interpoleFFT[1];
        }else{
            return 1;
        }
    }else{
        if(interpole.length()>0){
            return interpole[1];
        }else{
            return 1;
        }
    }
}

double ILAFile::clutter()
{
    if(compressed){
        return noiseFFT;
    }else{
        return noise;
    }
}


//ChartView *ILAFile::FastFFTView(int trg)
//{
//    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
//    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
//    Chart *chart = new Chart();
//    chart->addAxis(asseX, Qt::AlignBottom);
//    chart->addAxis(asseY, Qt::AlignLeft);
//    asseY->setTitleText("dB/2");

//    Trigger *trigger = triggers[trg];
//    int triggerI = vrmstart;
//    int triggerL = vrmstart+trigger->FFTM.length();
//    double fftmax = interpoleFFT[1] / 2;

//    QtCharts::QLineSeries *serie = new QtCharts::QLineSeries();
//    QtCharts::QLineSeries *serie3 = new QtCharts::QLineSeries(); //-3dB
//    QtCharts::QLineSeries *serie20 = new QtCharts::QLineSeries(); //-20dB
//    QtCharts::QLineSeries *serie27 = new QtCharts::QLineSeries(); //-6dB
//    QtCharts::QLineSeries *serie25 = new QtCharts::QLineSeries(); //-10dB
//    QtCharts::QLineSeries *serieN = new QtCharts::QLineSeries(); //noise
//    QtCharts::QLineSeries *serieM = new QtCharts::QLineSeries(); //Max
//    QtCharts::QLineSeries *serieC = new QtCharts::QLineSeries(); //center

//    serieM->append(triggerI,fftmax);
//    serieM->append(triggerL,fftmax);
//    serie3->append(triggerI,fftmax-3);
//    serie3->append(triggerL,fftmax-3);
//    serie20->append(triggerI,fftmax-20);
//    serie20->append(triggerL,fftmax-20);
//    serie25->append(triggerI,fftmax-25);
//    serie25->append(triggerL,fftmax-25);
//    serie27->append(triggerI,fftmax-27);
//    serie27->append(triggerL,fftmax-27);
//    serieN->append(triggerI,noiseFFT/2);
//    serieN->append(triggerL,noiseFFT/2);
//    serieC->append(triggers[triggerXFFT]->indexMaxFFT,0);
//    serieC->append(triggers[triggerXFFT]->indexMaxFFT,100);

//    for(int i=0; i < trigger->FFTM.length();i++){
//        serie->append(i+triggerI,trigger->FFTM[i]/2);
//    }

//    serie->setName("Fast-Time Compressed Level [dB]");
//    serie->setColor(QColor(10, 10, 10));
//    chart->addSeries(serie);
//    serie->attachAxis(asseX);
//    serie->attachAxis(asseY);
//    serie->setPointsVisible(true);

//    serieM->setName("Max");
//    serieM->setColor(QColor(22, 22, 242));
//    chart->addSeries(serieM);
//    serieM->attachAxis(asseX);
//    serieM->attachAxis(asseY);

//    serieC->setName("Center");
//    serieC->setColor(QColor(22, 22, 242));
//    chart->addSeries(serieC);
//    serieC->attachAxis(asseX);
//    serieC->attachAxis(asseY);

//    serie3->setName("-3dB");
//    serie3->setColor(QColor(45, 195, 45));
//    chart->addSeries(serie3);
//    serie3->attachAxis(asseX);
//    serie3->attachAxis(asseY);

//    serie20->setName("-20dB");
//    serie20->setColor(QColor(45, 195, 195));
//    chart->addSeries(serie20);
//    serie20->attachAxis(asseX);
//    serie20->attachAxis(asseY);

//    serie25->setName("-25dB");
//    serie25->setColor(QColor(195, 45, 195));
//    chart->addSeries(serie25);
//    serie25->attachAxis(asseX);
//    serie25->attachAxis(asseY);

//    serie27->setName("-27dB");
//    serie27->setColor(QColor(45, 135, 45));
//    chart->addSeries(serie27);
//    serie27->attachAxis(asseX);
//    serie27->attachAxis(asseY);

//    serieN->setName("Clutter");
//    serieN->setColor(QColor(195, 45, 45));
//    chart->addSeries(serieN);
//    serieN->attachAxis(asseX);
//    serieN->attachAxis(asseY);


//    ChartView *view = new ChartView(chart);
//    view->setRenderHint(QPainter::Antialiasing);
//    return view;
//}

//QWidget *ILAFile::map3D()
//{
//    Q3DSurface *graph = new Q3DSurface();
//    QWidget *container = QWidget::createWindowContainer(graph);

//    graph->setAxisX(new QValue3DAxis);
//    graph->setAxisY(new QValue3DAxis);
//    graph->setAxisZ(new QValue3DAxis);

//    QSurfaceDataProxy *dataProxy = new QSurfaceDataProxy();
//    QSurface3DSeries *surfaceSeries = new QSurface3DSeries(dataProxy);
//    QSurfaceDataArray *dataArray = new QSurfaceDataArray;

//    const int sampleCountX = 64;
//    const int sampleCountZ = triggers.first()->FFTM.length();
//    const float sampleMin = 0.0f;
//    const float sampleMax = triggers.first()->FFTM.length();

//    float stepX = (sampleMax - sampleMin) / float(sampleCountX - 1);
//    float stepZ = (sampleMax - sampleMin) / float(sampleCountZ - 1);


//    dataArray->reserve(sampleCountZ);
//    for (int i = 0 ; i < sampleCountZ ; i++) {
//        QSurfaceDataRow *newRow = new QSurfaceDataRow(sampleCountX);

//        float z = qMin(sampleMax, (i * stepZ + sampleMin));

//        int index = 0;
//        for (int j = 0; j < sampleCountX; j++) {
//            float x = qMin(sampleMax, (j * stepX + sampleMin));
//            double y = triggers[j]->FFTM[i];
//            (*newRow)[index++].setPosition(QVector3D(x, y, z));
//        }
//        *dataArray << newRow;
//    }

//    dataProxy->resetArray(dataArray);

//    surfaceSeries->setDrawMode(QSurface3DSeries::DrawSurfaceAndWireframe);
//    surfaceSeries->setFlatShadingEnabled(true);

//    graph->axisX()->setLabelFormat("%.2f");
//    graph->axisZ()->setLabelFormat("%.2f");
//    graph->axisX()->setRange(sampleMin, sampleMax);
//    graph->axisZ()->setRange(sampleMin, sampleMax);
//    graph->axisY()->setRange(noiseFFT, 100.0f);

//    graph->axisX()->setLabelAutoRotation(30);
//    graph->axisY()->setLabelAutoRotation(90);
//    graph->axisZ()->setLabelAutoRotation(30);
//    graph->activeTheme()->setType(Q3DTheme::ThemePrimaryColors);

//    graph->addSeries(surfaceSeries);

//    surfaceSeries->setFlatShadingEnabled(false); // Disabilita lo shading piatto
//    surfaceSeries->setDrawMode(QSurface3DSeries::DrawSurface); // Disegna solo la superficie
//    surfaceSeries->setMesh(QAbstract3DSeries::MeshPoint);

//    QLinearGradient gr;
//    gr.setColorAt(0.0, Qt::black);
//    gr.setColorAt(0.33, Qt::blue);
//    gr.setColorAt(0.67, Qt::red);
//    gr.setColorAt(1.0, Qt::yellow);

//    graph->seriesList().at(0)->setBaseGradient(gr);
//    graph->seriesList().at(0)->setColorStyle(Q3DTheme::ColorStyleRangeGradient);

//    return container;

//}
