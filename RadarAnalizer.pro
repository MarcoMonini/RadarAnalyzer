QT       += core gui charts printsupport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

CONFIG += c++11 # c++17

win32:LIBS += -lws2_32
LIBS += -lz

LIBS += -lfftw3
LIBS += -L"$$_PRO_FILE_PWD_"

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    Analizer/sidelobesview.cpp \
    Analizer/analizer.cpp \
    Analizer/channel.cpp \
    Analizer/channelreport.cpp \
    Analizer/channelview.cpp \
    Analizer/chart.cpp \
    Analizer/chartview.cpp \
    Analizer/compressionview.cpp \
    Analizer/fileview.cpp \
    Analizer/ilafile.cpp \
    Analizer/mapwidget.cpp \
    Analizer/reportview.cpp \
    Analizer/trigger.cpp \
    Analizer/callout.cpp

HEADERS += \
    mainwindow.h \
    Analizer/sidelobesview.h \
    Analizer/analizer.h \
    Analizer/channel.h \
    Analizer/channelreport.h \
    Analizer/channelview.h \
    Analizer/chart.h \
    Analizer/chartview.h \
    Analizer/compressionview.h \
    Analizer/fileview.h \
    Analizer/ilafile.h \
    Analizer/mapwidget.h \
    Analizer/reportview.h \
    Analizer/trigger.h \
    Analizer/callout.h

FORMS += \
    mainwindow.ui \
    Analizer/sidelobesview.ui \
    Analizer/analizer.ui \
    Analizer/channelview.ui \
    Analizer/compressionview.ui \
    Analizer/fileview.ui \
    Analizer/reportview.ui

RESOURCES += \
    resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
DISTFILES +=
