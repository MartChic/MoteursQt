#include "arduino.h"
#include "smtp.h"
#include "globales.h"
#include <QApplication>

using namespace std::chrono;

arduino::arduino(QString serPort)
{
    ArduinoPort = serPort;
    ArduinoInit();
}

void arduino::deplace(QString strDeplace, QString moteur)
{
    if(!serialPort->isOpen() || strDeplace.toDouble() == 0.0 ){
        emit finDeplacement();
        return;
    }

    stop();

    int pasdeplacement = 0;

    QByteArray buftemp;
    QString line;

    switch (moteur.at(0).toLatin1()) {
    case 'C':
        moteurEnDeplacement = 1;
        break;
    case 'T':
        moteurEnDeplacement = 2;
        break;
    case 'P':
        moteurEnDeplacement = 3;
        break;
    case 'Z':
        moteurEnDeplacement = 4;
        break;
    case 'R':
        moteurEnDeplacement = 3;
        break;
    }

    emit debutDeplacement(strDeplace, moteurEnDeplacement);

    strDeplace = QString::number(qRound(strDeplace.toDouble()*100));

    moteur += strDeplace;
    buftemp = moteur.toLatin1();

    serialPort->waitForReadyRead(500);
    serialPort->readAll();
    serialPort->write(buftemp, buftemp.size());
    serialPort->waitForBytesWritten(1000);

    while(!line.contains('f'))
    {
        if(serialPort->canReadLine()) {
        while(serialPort->canReadLine())
        {
            line = serialPort->readLine(11).simplified();

            if(line.toInt()!=0)
            {
                pasdeplacement = line.toInt();
                emit valueChanged(moteurEnDeplacement, pasdeplacement);
                QApplication::processEvents();
            }
            else if(line.contains('f')) break;
        }}
        QApplication::processEvents();
    }

    moteurEnDeplacement = 0;

    emit finDeplacement();
}

void arduino::ArduinoInit()
{
    QMessageBox msgBox;
    msgBox.addButton(QMessageBox::Ok);

    serialPort = new QSerialPort(ArduinoPort);
    serialPort->setBaudRate(QSerialPort::Baud9600);
    serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if(!serialPort->open(QIODevice::ReadWrite)) {
        if(g.langue=="EN") msgBox.setText("Communication error on "+ArduinoPort);
        else msgBox.setText("Erreur de communication avec Arduino sur "+ArduinoPort);
        msgBox.exec();
        serialPort->close();
    }

    return;
}

void arduino::ArduinoDisconnect()
{
    serialPort->close();
}

void arduino::stop()
{
    if(serialPort->isOpen())
    {
        qDebug() << "Arduino stop";
        serialPort->write("s", 1);
        serialPort->waitForBytesWritten(1000);
    }
    else qDebug() << "Erreur Arduino Stop -> serialPort fermé";
}

void arduino::allumeLumiere()
{
    if(serialPort->isOpen()) serialPort->write("L1", 2);
}

void arduino::eteintLumiere()
{
    if(serialPort->isOpen()) serialPort->write("L0", 2);
}

bool arduino::isOpen()
{
    if(serialPort->isOpen()) return true;
    else return false;
}

void arduino::integre(char type, double charge)
{
    if(!serialPort->isOpen()) return;

    QString line = "";
    int compteurCourant = 0;
    QByteArray buftemp;
    buftemp.append(type);

    QEventLoop loop;
    int integrale = 0;

    connect(serialPort, SIGNAL(readyRead()), &loop, SLOT(quit()));

    if(type=='I')
        buftemp = (buftemp+QString::number(static_cast<uint>(charge*g.facteurCharge))).toLatin1();
    if(type=='Q')
        buftemp = (buftemp+QString::number(2000000)).toLatin1();
    if(type=='M')
        buftemp = (buftemp+QString::number(static_cast<int>(charge))).toLatin1();

    emit valeurIntegration(type, "0");

    qDebug() << "Intégration: "+buftemp;

    serialPort->write(buftemp, buftemp.size());
    if(!serialPort->waitForBytesWritten(1000)) qDebug() << "Erreur write buftemp";

    g.stop = false;

    while(!line.contains('f'))
    {
        loop.exec();
        while(serialPort->canReadLine())
        {
            line = serialPort->readLine(15).simplified();
            if(line.contains('f')) break;
            if(line.toInt() == integrale && g.monitorerCourant)
            {
                compteurCourant++;
                if(compteurCourant==200) courantBas();
                compteurCourant = 0;
            }
            integrale = line.toInt();
            emit valeurIntegration(type, line);
            if(g.rotationContinue) emit valeurRotation(18);
            QApplication::processEvents();
        }
    }
    qDebug() << "fin intégration" << line;

    disconnect(serialPort, SIGNAL(readyRead()), &loop, SLOT(quit()));

    g.rotationContinue = false;

    if(line.contains('f')) g.chargeMesuree = line.mid(line.indexOf('f')+1);
    else g.chargeMesuree = line;

    if(type=='I' || type=='Q') emit finIntegration(type, line);
}

void arduino::courantBas()
{
    g.monitorerCourant = false;

    if(g.courriel!="")
    {
        Smtp* smtp = new Smtp("Tandetron.RBS@gmail.com", g.mdpGoogle, "smtp.gmail.com", 465);
        smtp->sendMail("Tandetron.RBS@gmail.com", g.courriel, "Courant faible", "Vous recevez ce courriel parce que le courant mesuré en RBS est faible.");
    }
}

QByteArray arduino::readAll()
{
    if(!serialPort->isOpen()) return nullptr;
    else return serialPort->readAll();
}

bool arduino::canReadLine()
{
    return serialPort->canReadLine();
}

QByteArray arduino::readLine(int length)
{
    if(serialPort->isOpen()) return nullptr;
    return serialPort->readLine(length);
}

void arduino::rotation()
{
    if(serialPort->isOpen()) serialPort->write("G", 1);
    serialPort->waitForBytesWritten(1000);
}

void arduino::rotationLente()
{
    if(serialPort->isOpen()) serialPort->write("R", 1);
    serialPort->waitForBytesWritten(1000);
}

void arduino::ouvreCoupeFaraday()
{
    serialPort->write("F0");  // ouvre la coupe Faraday
}

void arduino::fermeCoupeFaraday()
{
    serialPort->write("F1");  // ferme la coupe Faraday
}

void arduino::pause()
{
    serialPort->write("b");
}
