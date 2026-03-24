#include <QFile>
#include <QMessageBox>
#include "globales.h"
#include "read_parameters.h"

read_parameters::read_parameters()
{
    QFile file("c:/MoteursQt/moteurs.ini");
    QString line;

    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::information(nullptr, "moteurs.ini", file.errorString()+"\n\n"+g.repertoire+"/moteurs.ini");
    }
    else {
        line = file.readLine(100);
        line = file.readLine(15);
        g.ArduinoPort = line.simplified();
        line = file.readLine(15);
        line = file.readLine(15);
        angle.PHI = line.toInt();
        line = file.readLine(15);
        line = file.readLine(15);
        angle.THETA = line.toInt();
        line = file.readLine(15);
        line = file.readLine(15);
        angle.PSI = line.toInt();
        line = file.readLine(15);
        line = file.readLine(15);
        angle.Z = line.toInt();
        line = file.readLine(15);
        line = file.readLine(15);
        g.centreX = line.toInt();
        line = file.readLine(15);
        line = file.readLine(15);
        g.centreY = line.toInt();
        line = file.readLine(35);
        line = file.readLine(15);
        g.positionFenetreCanalisation.setX(line.toInt());
        line = file.readLine(15);
        g.positionFenetreCanalisation.setY(line.toInt());
        line = file.readLine(35);
        line = file.readLine(15);
        g.facteurCharge = line.toInt();
        line = file.readLine(35);
        line = file.readLine(15);
        g.mmPixel = line.toDouble();
        line = file.readLine(35);
        line = file.readLine(15);
        g.langue = line.simplified();
        line = file.readLine(35);
        line = file.readLine(200);
        g.dernierRepertoire = line.simplified();
        g.repertoirePoint = g.dernierRepertoire;
        line = file.readLine(35);
        line = file.readLine(200);
        g.initialisationPhi = line.simplified();
    }

    file.close();

    return;

}

