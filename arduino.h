#ifndef DEPLACEMENT_H
#define DEPLACEMENT_H

#include <QObject>
#include <QSerialPort>
#include <QDebug>
#include <QMessageBox>
#include <QSerialPort>

class arduino : public QObject
{
    Q_OBJECT

private:
    QSerialPort *serialPort;
    QString ArduinoPort;
    void courantBas();

public:
    arduino(QString serialPort);
    virtual ~arduino() {}
    void deplace(QString, QString);
    void integre(char, double);
    bool isOpen();
    QByteArray readAll();
    bool canReadLine();
    QByteArray readLine(int);
    int moteurEnDeplacement = 0;
    QString deplacementDemande = "";
    void ArduinoInit();
    void ArduinoDisconnect();
    void rotation();
    void rotationLente();
    void ouvreCoupeFaraday();
    void fermeCoupeFaraday();
    void pause();

signals:
    void debutDeplacement(QString, int);
    void finDeplacement();
    void deplTermine();
    void valueChanged(int, int);
    void valeurIntegration(char, QString);
    void finIntegration(char, QString);
    void signalStop();
    void valeurRotation(int);
    void alerteCourantBas();

public slots:
    void allumeLumiere();
    void eteintLumiere();
    void stop();
};

#endif // DEPLACEMENT_H
