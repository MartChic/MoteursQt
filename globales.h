#ifndef GLOBALES_H
#define GLOBALES_H

#include <QObject>
#include <QPoint>
#include <QString>

QString toString(double num, int precision);

class globales
{
public:
    globales();
    QString langue = "FR";
    QString repertoire = "C:/MoteursQt/";
    QString repertoirePoint = "C:/MoteursQt/data/";
    QString courriel = "";
    QString nomFichier;
    QString tempsMesure;
    QString pythonPath;
    QString pythonScriptPath;
    int centreX;
    int centreY;
    int numpoint;
    int pointActuel;
    char type;
    int tempsListMode;
    double facteurCharge; // nombre de comptes par µC de l'intégrateur
    int typeIndex;
    double amplitude = 3;
    double pas = 0.1;
    double fluence = 20;
    double charge = 1;
    int min = 100;
    int max = 200;
    double xmin, ymin, xmax, ymax;
    QString ArduinoPort = "";
    QPoint positionFenetreCanalisation;
    bool stop = false;
    bool rotationContinue = false;
    QString chargeMesuree;
    QString dernierRepertoire = "C:/RBS/";
    bool monitorerCourant;
    double mmPixel = 0.158;
    bool listMode = false;
    bool fichierCourant = false;
    QString initialisationPhi;
    int canalMin;
    int canalMax;
    QString mdpGoogle = "qfovsfesahoisjbu";
    int comptesCan;
    int rayonGros;
    int rayonPetit;
};

class angles {
public:
    int PHI;
    int THETA;
    int PSI;
    int Z;
};

class PointsMesure {
public:
    QPointF pointsmesure;
    QString nomFichier;
    QString repertoire;
    double charge;
    double phi;
    double psi;
    double theta;
    double z;
    int type;
    int rotationContinue;
};

extern globales g;
extern angles angle;
extern PointsMesure mesures[15];

#endif // GLOBALES_H
