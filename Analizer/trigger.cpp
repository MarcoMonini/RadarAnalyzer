#include "trigger.h"
#include "chart.h"
#include <QValueAxis>

/**
 * @brief Constructs a Trigger object.
 * @param riga List of strings.
 * @param ref_pulse Pointer to FFTW complex data.
 * @param start Starting index.
 * @param end Ending index.
 * @param ref_pulse_l Length of the reference pulse.
 * @param match Matching point.
 * @param fs Sampling frequency.
 */
Trigger::Trigger(QStringList riga,
                 fftw_complex *ref_pulse,
                 int start, int end, int ref_pulse_l,
                 int match, double fs)
{

    meanMag = 0; noise = 0; msps = fs;
    maxFFT=0; indexMaxFFT=0; noiseFFT=0; bias = 0;
    adcmax = 4096; adcmin = -4096; matching_point = match;
    M.clear(); FFTM.clear(); ritaglioADC.clear(); MFI.clear(); MFQ.clear();
    QList<double> I;
    QList<double> Q;

    num = riga[0].toDouble();
    riga.removeFirst();
    riga.removeLast();
    vrmstart = start; vrmend = end;

    if(PREVIEW){qDebug()<<"Trigger::Trigger("<<num<<")";}

    bias = mediana(riga);
    //----------------------------------------------------
    //DEMODULO TUTTO
    if(PREVIEW){qDebug()<<"Demodulation.";}
    int q=0; //contatore dell'indice I/Q
    int k=1; //contatore per la demodulazione I/Q
    //double m = 0; //modulo di I e Q
    for(int i=0;i<riga.length();i++){
        double val = riga[i].toDouble();
        val = val-bias;
        ritaglioADC.append(riga[i].toInt());
        //Demodulazione di ogni trigger
        //trovo I, Q e M per ogni Riga e estaggo la riga con il massimo M
        switch (k) {
        case 1:
            I.append(val);
            break;
        case 2:
            Q.append(val);
            q+=1; break;
        case 3:
            I.append(-val);
            break;
        case 4:
            Q.append(-val);
            q+=1; k=0; break;
        default: break;
        }
        k++;
    }
    //----------------------------------------------------
    //REMEZ
    if(PREVIEW){qDebug()<<"Remez Filter.";}
    int numTaps = 0;
    if(msps==50){numTaps=16;}
    else if(msps==25){numTaps=32;}
    else if(msps==12.5){numTaps=64;}
    if(numTaps>0){
        I = remezI(I,numTaps);
        Q = remezQ(Q,numTaps);
    }
    if(msps > 0 && msps < 50){
        //----------------------------------------------------
        //DECIMAZIONE
        if(PREVIEW){qDebug()<<"Undersampling to "<<msps<<" MSPS.";}
        int div = 50/msps;
        int len = (I.length()<=Q.length()) ? (I.length() / div) : (Q.length() / div);
        QList<double> decimI;
        QList<double> decimQ;
        for (int i = 0; i < len; i++) {
            decimI.append(I[i*div]);
            decimQ.append(Q[i*div]);
        }
        I = decimI;
        Q = decimQ;
    }
    int len = (I.length()<=Q.length()) ? I.length() : Q.length();
    for (int i = 0; i < len; i++) {
        M.append(modulo(I[i], Q[i]));
    }

    //----------------------------------------------------
    bool fft = (ref_pulse_l > 0 && ref_pulse_l == M.length()) ? true : false;
    if(fft){ //se devo comprimere
        //ATTENUO I PRIMI CAMPIONI con numeri casuali
        if(PREVIEW){qDebug()<<"Desaturation.";}
        int n = (msps > 0) ? 300/(50/msps) : 300;
        n = (I.length()>n) ? n : 0;
        for(int i=0;i<n;i++){
          // Genera un numero casuale tra -20 e 20
          int randomNumber = qrand() % 41 - 20;
          I[i] = randomNumber;
          randomNumber = qrand() % 41 - 20;
          Q[i] = randomNumber;
          M[i] = modulo(I[i],Q[i]);
        }
    }

    if(fft){
        //----------------------------------------------------
        //MATCHED FILTER
        pulseCompression(ref_pulse, ref_pulse_l, I, Q);
    }
    //----------------------------------------------------
    //TAGLIO ATTORNO AL TARGET PER TROVARE IL RUMORE
    calcolaNoise();
    //----------------------------------------------------
//    CALCOLO LA FASE
//    if(PREVIEW){qDebug()<<"CALCOLO LA FASE";}
//    if(vrmend!=0){
//        ritaglio = deleteElementsfromList(riga, vrmstart, vrmend);
//    }else{
//        ritaglio = riga;
//    }
//    int a = (ritaglio.length()/4)/2;
//    a = (a*4)+1;
//    int b = a+1;
//    std::complex<double> z(ritaglio[a].toDouble(),ritaglio[b].toDouble());
//    double phi = std::arg(z);
//    phase = phi*180/M_PI;
    //phase = 0;
    //----------------------------------------------------
    //TAGLIO I, Q, M e FFT SUL TARGET
    if(vrmend!=0){
        if(PREVIEW){qDebug()<<"RITAGLIO SUL TARGET";}

        deleteElementsfromList(ritaglioADC,ritaglioADC,vrmstart,vrmend);//OK
        deleteElementsfromList(M,M,vrmstart*msps/100,vrmend*msps/100);
        //deleteElementsfromList(I,I,vrmstart/2,vrmend/2);
        //deleteElementsfromList(Q,Q,vrmstart/2,vrmend/2);

        if(fft){
            ritagliaFFTM(matching_point,MFSEARCHMARGIN);
//            if(matching_point>0 && matching_point<FFTM.length()){
//                int s = 0, e = FFTM.length();
//                s = (matching_point<MFSEARCHMARGIN) ? 0 : matching_point-MFSEARCHMARGIN;
//                e = (matching_point+MFSEARCHMARGIN>FFTM.length()) ? FFTM.length() : matching_point+MFSEARCHMARGIN;
//                deleteElementsfromList(FFTM,FFTM,s,e);
//                deleteElementsfromList(MFI,MFI,s,e);
//                deleteElementsfromList(MFQ,MFQ,s,e);
//            }
        }
    }
    if(fft){
        //-----------------------------------------------------
        //TROVO IL MASSIMO SULLA COMPRESSIONE
        if(PREVIEW){qDebug()<<"TROVO IL MASSIMO SULLA COMPRESSIONE";}
        maxFFTfind();
    }

    if(ritaglioADC.length()){
        adcmax = *std::max_element(ritaglioADC.begin(), ritaglioADC.end());
        adcmin = *std::min_element(ritaglioADC.begin(), ritaglioADC.end());
    }

    meanMag = mediana(M);
}

/**
 * @brief Destructs the Trigger object.
 */
Trigger::~Trigger()
{
    M.clear(); FFTM.clear(); MFI.clear(); MFQ.clear(); ICM.clear();
}

/**
 * @brief Performs pulse compression.
 * @param ref_pulse Reference pulse data.
 * @param len Length of the data.
 * @param I List of I channel data.
 * @param Q List of Q channel data.
 */
void Trigger::pulseCompression(fftw_complex *ref_pulse, int len, QList<double> &I,QList<double> &Q)
{
    if(PREVIEW){qDebug()<<"Trigger::pulseCompression()";}
    fftw_plan p, p2;
    fftw_complex* _in = fftw_alloc_complex(len);
    fftw_complex* _out = fftw_alloc_complex(len);

    for(int i=0;i<len;i++){
        _in[i][0] = I[i];
        _in[i][1] = Q[i];
    }

    if(PREVIEW){qDebug()<< "forward...";}
    p = fftw_plan_dft_1d(len, _in, _out, FFTW_FORWARD, FFTW_ESTIMATE);
    fftw_execute(p);

    for(int i=0;i<len;i++){
        _out[i][0] = _out[i][0]/len;
        _out[i][1] = _out[i][1]/len;
    }

    if(PREVIEW){qDebug()<< "Complex Product...";}
    complexProduct(_out, ref_pulse, len, _in);
    if(PREVIEW){qDebug()<< "backward...";}
    p2 = fftw_plan_dft_1d(len, _in, _out, FFTW_BACKWARD, FFTW_ESTIMATE);
    fftw_execute(p2);

    for(int i=0;i<len;i++){
        MFI.append(_out[i][0]/len);
        MFQ.append(_out[i][1]/len);
        FFTM.append(modulo((_out[i][0]/len),(_out[i][1]/len)));
    }

    if(PREVIEW){qDebug()<< "Free & Destroy...";}
    fftw_free(_in);
    fftw_free(_out);
    fftw_destroy_plan(p);
    fftw_destroy_plan(p2);
    fftw_cleanup();

}

/**
 * @brief Calculates noise.
 */
void Trigger::calcolaNoise()
{
    if(PREVIEW){qDebug()<<"Clutter Noise estimation.";}
    if(vrmend!=0){
        QList<double> mnoise;
        if(vrmend+1600 < M.length()){
            //mnoise = deleteElementsfromList(M,vrmend+200,vrmend+1600);
            deleteElementsfromList(M,mnoise,vrmend+200,vrmend+1600);
            noise = mediana(mnoise);
        }else if(vrmstart > 1600){
            //mnoise = deleteElementsfromList(M,vrmstart-1600,vrmstart-200);
            deleteElementsfromList(M,mnoise,vrmstart-1600,vrmstart-200);
            noise = mediana(mnoise);
        }else{
            noise = mediana(M);
        }
    }else{
        noise = mediana(M);
    }

    if(FFTM.length()){
        noiseFFT = mediana(FFTM);
    }
}

/**
 * @brief Applies Remez filter to the I channel.
 * @param I Input list of doubles.
 * @param numTaps Number of taps for the filter.
 * @return Filtered I channel.
 */
QList<double> Trigger::remezI(QList<double> I, int numTaps)
{
    QList<double> coeff;
    if (numTaps == 16) {
        coeff = {0.004832290068307336, 0.01073113184771705, -0.02659825725862479, 0.011290517681823688,
                 0.05077266755762572, -0.10220876874110094, 0.01733256481120239, 0.5388807139139249,
                 0.5388807139139249, 0.01733256481120239, -0.10220876874110094, 0.05077266755762572,
                 0.011290517681823688, -0.02659825725862479, 0.01073113184771705, 0.004832290068307336};
    } else if (numTaps == 32) {
        coeff = {-0.0004517057112505829, -9.092192716014265E-5, 0.001717147971837361, 0.0005644719277005366,
                 -0.004572367896562199, -0.0020419447425946164, 0.009973293109749327, 0.005647200730746578,
                 -0.019220743819156186, -0.0134374938432679, 0.034723295552906985, 0.030057208688690093,
                 -0.06396506972819535, -0.07315459481829951, 0.1560986734141865, 0.4380961732798705,
                 0.4380961732798705, 0.1560986734141865, -0.07315459481829951, -0.06396506972819535,
                 0.030057208688690093, 0.034723295552906985, -0.0134374938432679, -0.019220743819156186,
                 0.005647200730746578, 0.009973293109749327, -0.0020419447425946164, -0.004572367896562199,
                 0.0005644719277005366, 0.001717147971837361, -9.092192716014265E-5, -0.0004517057112505829};
    }else if (numTaps == 64) {
        coeff = {7.699191566593265E-5, 2.228682840482139E-4, -7.38792086492326E-5, -4.608644604519763E-4,
                 -2.646645107286296E-4, 6.6853764663839E-4, 9.949778238756944E-4, -3.846337560485308E-4,
                 -0.0019438341797114633, -8.264721313332464E-4, 0.0024448066517587324, 0.0030449552124601513,
                 -0.001486236818479565, -0.005560705416685057, -0.0017756700232566874, 0.006734139751041991,
                 0.007233204051150776, -0.004425440911739848, -0.01316080248435472, -0.002978810914858847,
                 0.01612865476856681, 0.015275407893606766, -0.011735600522206038, -0.02945444114974887,
                 -0.004119780468019351, 0.03937186210319095, 0.034514181842914805, -0.03525559611239767,
                 -0.08466192705915226, -0.004819253675122245, 0.1988812282643948, 0.377872015705478,
                 0.377872015705478, 0.1988812282643948, -0.004819253675122245, -0.08466192705915226,
                 -0.03525559611239767, 0.034514181842914805, 0.03937186210319095, -0.004119780468019351,
                 -0.02945444114974887, -0.011735600522206038, 0.015275407893606766, 0.01612865476856681,
                 -0.002978810914858847, -0.01316080248435472, -0.004425440911739848, 0.007233204051150776,
                 0.006734139751041991, -0.0017756700232566874, -0.005560705416685057, -0.001486236818479565,
                 0.0030449552124601513, 0.0024448066517587324, -8.264721313332464E-4, -0.0019438341797114633,
                 -3.846337560485308E-4, 9.949778238756944E-4, 6.6853764663839E-4, -2.646645107286296E-4,
                 -4.608644604519763E-4, -7.38792086492326E-5, 2.228682840482139E-4, 7.699191566593265E-5};
    }

     QList<double> iFiltered = lFilter(I, coeff);
     return iFiltered;
}

/**
 * @brief Applies Remez filter to the Q channel.
 * @param Q Input list of doubles.
 * @param numTaps Number of taps for the filter.
 * @return Filtered Q channel.
 */
QList<double> Trigger::remezQ(QList<double> Q, int numTaps)
{
   QList<double> coeff;
    if (numTaps == 16) {
        coeff = {0.0, 0.01235924257005864, -0.006441621204105749, -0.024390738361450292,
                 0.05298220619701159, -0.01569235973308549, -0.11601610800490136, 0.2777238534796694,
                 0.6484850121152258, 0.2777238534796694, -0.11601610800490136, -0.01569235973308549,
                 0.05298220619701159, -0.024390738361450292, -0.006441621204105749, 0.01235924257005864};
    } else if (numTaps == 32) {
        coeff = {0.0, -0.00033075268349830143, 0.0005055450565921608, 0.0015486659301517935,
                 -0.0015029773483377013, -0.0045380853886443015, 0.0032826893059569656, 0.010818750035018632,
                 -0.005765994277614863, -0.02271553809327163, 0.00864932111573775, 0.04502161913185769,
                 -0.011390091105363716, -0.09382185565394742, 0.01336800743274302, 0.31401716749741276,
                 0.48591007732136476, 0.31401716749741276, 0.01336800743274302, -0.09382185565394742,
                 -0.011390091105363716, 0.04502161913185769, 0.00864932111573775, -0.02271553809327163,
                 -0.005765994277614863, 0.010818750035018632, 0.0032826893059569656, -0.0045380853886443015,
                 -0.0015029773483377013, 0.0015486659301517935, 0.0005055450565921608, -0.00033075268349830143};
    }else if (numTaps == 64) {
        coeff = {0.0, 1.9714352405750919E-4, 1.2473416572443883E-4, -2.915768487428068E-4,
                 -4.905201296840947E-4, 1.570836489752753E-4, 0.0010312796492573319, 5.107401433731086E-4,
                 -0.001340843796414147, -0.0018427722974823514, 7.786142659984633E-4, 0.0034128011778496005,
                 0.001288256173083499, -0.004166884836853877, -0.004834046926603832, 0.002601375446742812,
                 0.008721550803961827, 0.002402492112942373, -0.010522894173569866, -0.010631591252219607,
                 0.00721252621615988, 0.019651574509774075, 0.003638313659111631, -0.024746533084388594,
                 -0.022356655008912384, 0.01940255352805376, 0.04637776237423826, 0.00460626558480004,
                 -0.07047799662427255, -0.06453648679081464, 0.08839801176591947, 0.30330838519398434,
                 0.4049810142012676, 0.30330838519398434, 0.08839801176591947, -0.06453648679081464,
                 -0.07047799662427255, 0.00460626558480004, 0.04637776237423826, 0.01940255352805376,
                 -0.022356655008912384, -0.024746533084388594, 0.003638313659111631, 0.019651574509774075,
                 0.00721252621615988, -0.010631591252219607, -0.010522894173569866, 0.002402492112942373,
                 0.008721550803961827, 0.002601375446742812, -0.004834046926603832, -0.004166884836853877,
                 0.001288256173083499, 0.0034128011778496005, 7.786142659984633E-4, -0.0018427722974823514,
                 -0.001340843796414147, 5.107401433731086E-4, 0.0010312796492573319, 1.570836489752753E-4,
                 -4.905201296840947E-4, -2.915768487428068E-4, 1.2473416572443883E-4, 1.9714352405750919E-4};
    }
    QList<double> qFiltered = lFilter(Q, coeff);
    return qFiltered;
}

/**
 * @brief Finds the maximum FFT value.
 */
void Trigger::maxFFTfind()
{
    maxFFT = 0;
    for(int i=0;i<FFTM.length();i++){
        if(FFTM[i]>maxFFT){
            maxFFT = FFTM[i];
            indexMaxFFT = i;
        }
    }
}

/**
 * @brief Trims FFT magnitude around the target.
 * @param center Center index.
 * @param margin Margin around the center.
 */
void Trigger::ritagliaFFTM(int center, int margin)
{
    if(center>0 && center<FFTM.length()){
        int s = 0, e = FFTM.length();
        s = (center < margin) ? 0 : center-margin;
        e = (center+margin > FFTM.length()) ? FFTM.length()-1 : center+margin;
        deleteElementsfromList(FFTM,FFTM,s,e);
        deleteElementsfromList(MFI,MFI,s,e);
        deleteElementsfromList(MFQ,MFQ,s,e);
    }
}

/**
 * @brief Creates an ADC QLineSeries.
 * @return Pointer to QLineSeries representing ADC data.
 */
QtCharts::QLineSeries *Trigger::adc()
{
    QtCharts::QLineSeries * adc = new QtCharts::QLineSeries();
    for(int i=0;i<ritaglioADC.length();i++){
        adc->append(i+vrmstart,ritaglioADC[i]);
    }
    adc->setOpacity(0.6);
    return adc;
}

/**
 * @brief Generates a chart view for IQ and magnitude.
 * @return Pointer to ChartView for IQ/M chart.
 */
ChartView *Trigger::IQMChartView()
{
    if(PREVIEW){qDebug()<<"*Trigger::IQMChartView()";}
    //GRAFICO IQM
    QtCharts::QValueAxis *asseXIQ = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseYIQ = new QtCharts::QValueAxis();
    asseXIQ->setLabelFormat("%i");
    asseXIQ->setTickCount(9);
    asseYIQ->setTickCount(5);
    Chart *chartIQ = new Chart();
    chartIQ->addAxis(asseXIQ, Qt::AlignBottom);
    chartIQ->addAxis(asseYIQ, Qt::AlignLeft);
    //Serie
    QtCharts::QLineSeries *seriesI = new QtCharts::QLineSeries();
    QtCharts::QLineSeries *seriesQ = new QtCharts::QLineSeries();
    QtCharts::QLineSeries *seriesM = new QtCharts::QLineSeries();
    int start = vrmstart*msps/100;

    QList<double> I, Q, M;
    int q=0; //contatore dell'indice I/Q
    int k=0; //contatore per la demodulazione I/Q
    //double m = 0; //modulo di I e Q

    //DEMODULO a partire da ritaglioADC
    for(int i=0;i<ritaglioADC.length();i++){
        int val = ritaglioADC[i]-bias;
        switch (k) {
        case 1:
            I.append(val);
            break;
        case 2:
            Q.append(val);
            q+=1; break;
        case 3:
            I.append(-val);
            break;
        case 4:
            Q.append(-val);
            q+=1; k=0; break;
        default: break;
        }
        k++;
    }

    //REMEZ
    int numTaps = 0;
    if(msps==50){numTaps=16;}
    else if(msps==25){numTaps=32;}
    else if(msps==12.5){numTaps=64;}
    if(numTaps>0){
        I = remezI(I,numTaps);
        Q = remezQ(Q,numTaps);
    }

    if(msps > 0 && msps < 50){
        //DECIMAZIONE
        int div = 50/msps;
        int len = (I.length()<=Q.length()) ? (I.length() / div) : (Q.length() / div);
        QList<double> decimI;
        QList<double> decimQ;
        for (int i = 0; i < len; i++) {
            decimI.append(I[i*div]);
            decimQ.append(Q[i*div]);
        }
        I = decimI;
        Q = decimQ;
    }
    int len = (I.length()<=Q.length()) ? I.length() : Q.length();
    for (int i = 0; i < len; i++) {
        M.append(invdb(modulo(I[i], Q[i])));
    }
    int imax = *std::max_element(I.begin(), I.end());
    int imin = *std::min_element(I.begin(), I.end());
    int qmax = *std::max_element(Q.begin(), Q.end());
    int qmin = *std::min_element(Q.begin(), Q.end());
    int mmax = *std::max_element(M.begin(), M.end());
    int mmin = *std::min_element(M.begin(), M.end());
    int iqmmax = std::max({imax,qmax,mmax});
    int iqmmin = std::min({imin,qmin,mmin});

    for (int i = 0; i < len; i++) {
        seriesI->append(i+start, I[i]);
        seriesQ->append(i+start, Q[i]);
        seriesM->append(i+start, M[i]);
    }

    asseYIQ->setRange(iqmmin,iqmmax);
    seriesI->setName("I");
    seriesI->setColor(QColor(34, 139, 34));
    seriesQ->setName("Q");
    seriesQ->setColor(QColor(220, 20, 60));
    seriesM->setName("M");
    seriesM->setColor(QColor(0,0,225));
    chartIQ->addSeries(seriesI);
    chartIQ->addSeries(seriesQ);
    chartIQ->addSeries(seriesM);
    seriesI->attachAxis(asseXIQ);
    seriesI->attachAxis(asseYIQ);
    seriesQ->attachAxis(asseXIQ);
    seriesQ->attachAxis(asseYIQ);
    seriesM->attachAxis(asseXIQ);
    seriesM->attachAxis(asseYIQ);

    ChartView *viewIQ = new ChartView(chartIQ);

    viewIQ->setRenderHint(QPainter::Antialiasing);

    return viewIQ;
}

/**
 * @brief Generates a chart view for fast FFT.
 * @return Pointer to ChartView for FFT view.
 */
ChartView *Trigger::FastFFTView()
{
    if(PREVIEW){qDebug()<<"*Trigger::FastFFTView()";}
    QtCharts::QValueAxis *asseX = new QtCharts::QValueAxis();
    QtCharts::QValueAxis *asseY = new QtCharts::QValueAxis();
    Chart *chart = new Chart();
    chart->addAxis(asseX, Qt::AlignBottom);
    chart->addAxis(asseY, Qt::AlignLeft);
    asseY->setTitleText("dB/2");

    int delta = 0;
    if(indexMaxFFT<MFCUTMARGIN){
        delta = MFCUTMARGIN - indexMaxFFT;
    }else if(indexMaxFFT>((2*MFSEARCHMARGIN)-MFCUTMARGIN)){
        delta = indexMaxFFT - ((2*MFSEARCHMARGIN)-MFCUTMARGIN);
    }
    int triggerI = (matching_point<MFCUTMARGIN) ? 0 : matching_point-MFCUTMARGIN+delta;
    int triggerL = triggerI+FFTM.length();

    double fftmax = maxFFT/2;
    QtCharts::QLineSeries *serie = new QtCharts::QLineSeries();
    QtCharts::QLineSeries *serie3 = new QtCharts::QLineSeries(); //-3dB
    QtCharts::QLineSeries *serie20 = new QtCharts::QLineSeries(); //-20dB
    QtCharts::QLineSeries *serie27 = new QtCharts::QLineSeries(); //-6dB
    QtCharts::QLineSeries *serie25 = new QtCharts::QLineSeries(); //-10dB
    QtCharts::QLineSeries *serieN = new QtCharts::QLineSeries(); //noise
    QtCharts::QLineSeries *serieM = new QtCharts::QLineSeries(); //Max
    QtCharts::QLineSeries *serieC = new QtCharts::QLineSeries(); //center

    serieM->append(triggerI,fftmax);
    serieM->append(triggerL,fftmax);
    serie3->append(triggerI,fftmax-3);
    serie3->append(triggerL,fftmax-3);
    serie20->append(triggerI,fftmax-20);
    serie20->append(triggerL,fftmax-20);
    serie25->append(triggerI,fftmax-25);
    serie25->append(triggerL,fftmax-25);
    serie27->append(triggerI,fftmax-27);
    serie27->append(triggerL,fftmax-27);
    serieN->append(triggerI,noiseFFT/2);
    serieN->append(triggerL,noiseFFT/2);
    if(matching_point>0){
        serieC->append(matching_point,-100);
        serieC->append(matching_point,fftmax);
    }else{
        serieC->append(indexMaxFFT,-100);
        serieC->append(indexMaxFFT,fftmax);
    }

    for(int i=0; i < FFTM.length();i++){
        serie->append(i+triggerI,FFTM[i]/2);
    }

    serie->setName("Fast-Time Compressed Level [dB]");
    serie->setColor(QColor(10, 10, 10));
    chart->addSeries(serie);
    serie->attachAxis(asseX);
    serie->attachAxis(asseY);
    serie->setPointsVisible(true);

    serieM->setName("Max");
    serieM->setColor(QColor(22, 22, 242));
    chart->addSeries(serieM);
    serieM->attachAxis(asseX);
    serieM->attachAxis(asseY);

    serieC->setName("Center");
    serieC->setColor(QColor(22, 22, 242));
    chart->addSeries(serieC);
    serieC->attachAxis(asseX);
    serieC->attachAxis(asseY);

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

/**
 * @brief Converts a value to decibels.
 * @param val Input value.
 * @return Value in decibels.
 */
double db(double val){
    return 20*log10(val);
}
/**
 * @brief Converts decibels to a linear scale.
 * @param db Input value in decibels.
 * @return Linear-scale value.
 */
double invdb(double db){
    double exp = db/20;
    double val = qPow(10,exp);
    return val;
}
/**
 * @brief Calculates the mean of a list.
 * @param arr List of double values.
 * @return Mean value.
 */
double media(QList<double> arr){
    double tot = 0;
    for(int i=0;i<arr.length();i++){
        tot += arr[i];
    }
    tot = tot/arr.length();
    return tot;
}
/**
 * @brief Calculates the median of a QString list.
 * @param arr List of QString.
 * @return Median value as double.
 */
double mediana(QList<QString> arr){
    arr.sort();
    int idx = arr.length()/2;
    double val = arr[idx].toDouble();
    return val;
}
/**
 * @brief Calculates the median of a list of doubles.
 * @param arr List of double values.
 * @return Median value.
 */
double mediana(QList<double> arr){
    std::sort(arr.begin(),arr.end());
    int idx = arr.length()/2;
    double val = arr[idx];
    return val;
}
/**
 * @brief Calculates the magnitude in decibels from two components.
 * @param a First component.
 * @param b Second component.
 * @return Magnitude in decibels.
 */
double modulo(double a, double b){
    double m;
    m = qSqrt((a*a)+(b*b));
    if(m==0) {
        return m;
    }
    m = db(m);
    return m;
}
/**
 * @brief Extracts a sublist from a QStringList.
 * @param arr Input list.
 * @param l Left index.
 * @param r Right index.
 * @return Extracted sublist.
 */
QStringList deleteElementsfromList(QStringList arr, int l, int r)
{
    if(arr.length()<l){
        return arr;
    }
    if(arr.length()<r){
        r = arr.length()-1;
    }
    QStringList newArr;
    for(int j=l; j<=r; j++){
        newArr.append(arr[j]);
    }
    return newArr;
}
/**
 * @brief Deletes elements from a QList<double> between two indices.
 * @param input Input list.
 * @param output Output list with selected elements.
 * @param l Left index.
 * @param r Right index.
 */
void deleteElementsfromList(const QList<double> &input, QList<double> &output, int l, int r)
{
    QList<double>* tmp = new QList<double>;
    if(input.length()<l){
        for(int j=0; j<=input.length()-1; j++){
            tmp->append(input[j]);
        }
    }else{
        if(input.length()<r){
            r = input.length()-1;
        }
        for(int j=l; j<=r; j++){
            tmp->append(input[j]);
        }
    }
    output.clear();
    output = *tmp;
    delete tmp;
}
/**
 * @brief Deletes elements from a QList<int> between two indices.
 * @param input Input list.
 * @param output Output list with selected elements.
 * @param l Left index.
 * @param r Right index.
 */
void deleteElementsfromList(const QList<int> &input, QList<int> &output, int l, int r)
{
    QList<int>* tmp = new QList<int>;
    if(input.length()<l){
        for(int j=0; j<=input.length()-1; j++){
            tmp->append(input[j]);
        }
    }else{
        if(input.length()<r){
            r = input.length()-1;
        }
        for(int j=l; j<=r; j++){
            tmp->append(input[j]);
        }
    }
    output.clear();
    output = *tmp;
    delete tmp;
}
/**
 * @brief Computes the product of two complex numbers.
 * @param z First complex number.
 * @param w Second complex number.
 * @return Product of the two complex numbers.
 */
std::complex<double> complexProduct(std::complex<double> z, std::complex<double> w)
{
    double a = real(z); double b = imag(z);
    double c = real(w); double d = imag(w);
    double realp = (a*c)-(b*d);
    double imagp = (a*d)+(b*c);
    std::complex<double> prod(realp,imagp);

    return prod;
}
/**
 * @brief Computes element-wise complex product of FFTW complex arrays.
 * @param arr1 First complex array.
 * @param arr2 Second complex array.
 * @param len Length of arrays.
 * @param out Output array to store results.
 */
void complexProduct(fftw_complex *arr1, fftw_complex *arr2, int len, fftw_complex *out)
{
    for (int i=0;i<len;i++) {
         double a = arr1[i][0];  double b = arr1[i][1];
         double c = arr2[i][0];  double d = arr2[i][1];
         double realp = (a*c)-(b*d);
         double imagp = (a*d)+(b*c);
        out[i][0] = realp;
        out[i][1] = imagp;
    }
}
/**
 * @brief Applies a FIR filter to the signal.
 * @param signal Input signal.
 * @param coeffs Filter coefficients.
 * @return Filtered signal.
 */
QList<double> lFilter(QList<double> &signal, QList<double> &coeffs){
    QList<double> filtered;
    filtered.reserve(signal.size());  // Ottimizza l'allocazione della memoria
    for (int i = 0; i < signal.size(); ++i) {
        filtered.append(0.0);  // Aggiunge '0.0' per ogni elemento
    }
    int taps = coeffs.size();
    for (int n = 0; n < signal.size(); ++n) {
        for (int k = 0; k < taps; ++k) {
            if (n - k >= 0) {
                filtered[n] += coeffs[k] * signal[n - k];
            }
        }
    }
    return filtered;
};



