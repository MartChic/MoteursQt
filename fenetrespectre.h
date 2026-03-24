#ifndef FENETRESPECTRE_H
#define FENETRESPECTRE_H

#include <QObject>
#include <QWidget>
#include <QtCharts>
#include <QLineSeries>
#include <QTimer>
#include <QAction>
#include "listecourriel.h"

class mwChartView : public QChartView
{
    Q_OBJECT

public:
    mwChartView(QChart *chart);
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    bool m_isTouching;
    QMenu contextMenu;
    QAction actionDezoom;
    QAction actionEnregistrer;
    QAction actionLog;
    QAction actionEffacer;
    QAction actionStop;
    QAction actionStart;

signals:
    void positionSouris(const QPointF &, bool);
    void unzoom(QString);
    void zoom();
    void fenetreEnregistrer();
    void toggleLog(QString);
    void efface(QString);
    void stop();
    void start();
};

class mwChartView;

class fenetreSpectre : public QDialog
{
    Q_OBJECT
public:
    explicit fenetreSpectre(QWidget *parent = nullptr);
    QPushButton *boutonStart = new QPushButton("Démarrer");
    QPushButton *boutonStop = new QPushButton("Stop");
    QPushButton *boutonClear = new QPushButton("Effacer");
    QPushButton *boutonEnregistrer = new QPushButton("Enregistrer");
    QPushButton *boutonLog = new QPushButton("Log");
    QPushButton *boutonMesurer = new QPushButton("Mesurer");
    QPushButton *boutonZoomVerticalAuto = new QPushButton("A");
    QLabel *labelStat = new QLabel("live time: \nreal time: ");
    QLabel *labelCourant = new QLabel();
    QLabel *labelPosX = new QLabel("");
    QValueAxis *axeX = new QValueAxis();
    QValueAxis *axeY = new QValueAxis();
    QLogValueAxis *axeLogY = new QLogValueAxis();
    QChart *spectreGraph = new QChart();
    mwChartView *chartV;
    QLineSeries *fsSerieSpectre = new QLineSeries();
    bool acquisitionEnCours = false;
    bool zoomActif = false;
    QString nomFichierMesure = "";
    QString chargeMesuree = "";
    QTimer *timer = new QTimer();
    QElapsedTimer tempsTotal;
    int tempsEcoule;

private:
    double ymax = 10.0;
    int xmin = 0;
    int xmax = 1023;
    bool boolLogRBS = false;
    QTimer tempsMesure;
    void closeEvent(QCloseEvent *bar);
    listeCourriel *listeAdresses = new listeCourriel();
    long spectreADC[1024] = { };
    QGridLayout *l;
    QVBoxLayout *layoutGraphiques;
    bool enregistrerFichier = true;
    bool mesureEnCours = false;
    QString liveTime, realTime;
    QString description;
    QTimer *timerListMode;
    bool tempsListModeTimeout = false;
    int indexListMode = 0;
    qint64 tempsTemporaire;
    double chargeTemporaire;
    double test = 0;
    long ADC[1024] = {};
    QStringList listeStat;

    int listModeTemp[1024] = {0};
    int comptesListMode;
    QFile *fichierListMode;
    QFile *fichierCourant;
    int temps;

private slots:
    void zoomVerticalAuto(bool);
    void listModeTimeout();
    void tempsIntegrationStop();

public slots:
    void lireSpectre();
    void chartUpdate(char type, QString line);
    void start();
    void stop();
    void effacer(QString fenetre);
    void enregistrer();
    void enregistrerFichiers();
    void axeLog(QString fenetre);
    void zoomReset(QString fenetre);
    void initialisation();
    void positionSouris(const QPointF &point, bool);
    void zoom();
    void mesurer();
    void fenetreFinIntegration(char, QString);
    void lancerMesure(char type, double charge);

signals:
    void clicStop();
    void fermetureFenetreSpectre();
    void finIntegration();
};


#endif // FENETRESPECTRE_H
