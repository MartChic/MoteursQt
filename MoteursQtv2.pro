#-------------------------------------------------
#
# Project created by QtCreator 2014-05-20T11:53:00
#
#-------------------------------------------------

QT       += core gui multimediawidgets multimedia serialport charts

QT.testlib.CONFIG -= console

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = MoteursQtv2
TEMPLATE = app

SOURCES  += main.cpp\
    arduino.cpp \
    barreprogres.cpp \
    confirmationnomfichier.cpp \
    dialog_marges.cpp \
    dialog_matricecanalisation.cpp \
    dialog_mesure.cpp \
    globales.cpp \
    imagewidget.cpp \
    listecourriel.cpp \
    lorentz.cpp \
    mainwindow.cpp \
    dialog_image.cpp \
    dialog_canalisation.cpp \
    dialog_nomfichier.cpp \
    dialogrockingconfirmation.cpp \
    mcblibusb.cpp \
    parametres.cpp \
    questioncharge.cpp \
    smtp.cpp \
    fenetrespectre.cpp

HEADERS  += mainwindow.h \
    arduino.h \
    barreprogres.h \
    confirmationnomfichier.h \
    dialog_image.h \
    dialog_canalisation.h \
    dialog_marges.h \
    dialog_matricecanalisation.h \
    dialog_mesure.h \
    dialog_nomfichier.h \
    dialogrockingconfirmation.h \
    globales.h \
    imagewidget.h \
    libusb.h \
    listecourriel.h \
    mcblibusb.h \
    parametres.h \
    questioncharge.h \
    smtp.h \
    fenetrespectre.h

FORMS    += mainwindow.ui \
    dialog_canalisation.ui \
    dialog_marges.ui \
    dialog_matricecanalisation.ui \
    dialog_nomfichier.ui \
    dialogrockingconfirmation.ui \
    questioncharge.ui

INCLUDEPATH += $$PWD/.
DEPENDPATH += $$PWD/.

RESOURCES += \
    images.qrc

RC_ICONS = images/MoteursQt.ico

win32:CONFIG(release, debug|release): LIBS += -L$$PWD -lusb1
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PWD -lusb1
else:unix: LIBS += -L$$PWD/libusb-win32-bin-1.2.6.0/lib/msvc/ -llibusb

INCLUDEPATH += $$PWD/.
DEPENDPATH += $$PWD/.
