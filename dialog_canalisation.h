#ifndef DIALOG_CANALISATION_H
#define DIALOG_CANALISATION_H

#include <QDialog>
#include <QtCharts>
#include <QPainter>
#include "listecourriel.h"

namespace Ui {
class Dialog_canalisation;
}

class myChartView;

class Dialog_canalisation : public QDialog
{
    Q_OBJECT

public:
    explicit Dialog_canalisation(QWidget *parent = nullptr);
    ~Dialog_canalisation();
    void DeplacementCanalisation(QString deplace, QString moteur);
    void trouverDirectionCanalisation();
    void finCanalisation();

private slots:
    void on_boutonGo_clicked();
    void on_boutonCanalisation_clicked();
    void on_Rocking_clicked();
    void closeEvent(QCloseEvent *event) override;
    void updateCanAngles();
    bool ifCanalisationStop();
    void positionSouris(const QPointF &, bool);
    void canStop();
    void updateGraphique(char, QString);
    void effacerPics(bool effacerFits=true);
    void enregistrerMesure();
    void rechargerMesure();
    void changerMarges();
    void on_editCourriel_editingFinished();
    void smooth();
    void changerBornesCanalisation();

public slots:
    void setCourriel(QString courriel);

private:
    Ui::Dialog_canalisation *ui;
    double thetaCan;
    double phiCan;
    double psiCanA;
    double psiCanB;
    double amplitudePhi = 0;
    double amplitudeTheta = 0;
    double amplitudePsi = 0;
    int comptesCan=0;
    unsigned long comptesCanalisation[10000] = { };
    QLineSeries *series;
    bool canalisationStop = false;
    QChart *chart = new QChart();
    QChart *chartCanalisation = new QChart();
    double fluenceInt;
    int amplitudeInt;
    int pasInt;
    int amplitudePhiInt;
    int amplitudeThetaInt;
    int amplitudePsiInt;
    QString repertoire = "C:/MoteursQt/data/";
    void WriteRockingCurve(QString fichierRocking);
    listeCourriel *listeAdresses = new listeCourriel();
    int phiInit;
    int thetaInit;
    int psiInit;
    void readSpec(char, double);
    void WriteCanalisation(QString fichierCanalisation = "canalisation.dat");
    myChartView *chartView;
    QChartView *chartCanalisationView;
    bool rockPhi, rockTheta, rockPsi;
    QStringList files;
    QObject *parent;
    QProcess *zip;
    QStringList arguments;
    QString typeRocking;
    long matriceSpectre[2000][1024] = { };
    void enlevePoint();

signals:
    void valueCanChanged();
    void lancerDeplacement();
    void deplacementDemande(QString deplace, QString moteur);
    void acquisitionDemarree();
    void adresseChangee(QString);
    void adresseReglee(QString);

protected:
    virtual void keyPressEvent(QKeyEvent* keyEvent) override {
        if(keyEvent->key() == Qt::Key_Z && keyEvent->modifiers() == Qt::ControlModifier) enlevePoint();
    }
};

class myChartView : public QChartView
{
    Q_OBJECT

public:
    myChartView(QChart *chart, QWidget *parent = nullptr);
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void removeFits();
    double pointsCanaux[9] = { };
    bool picFitte[9] = {false};

public slots:
    void reorganiser();

protected slots:
    void drawForeground(QPainter *painter, const QRectF &rect) override;
    void ajouterPic(double);

private:
    QPointF position;
    QRubberBand * rubberBand;
    double fitPic(QPoint, QPoint);

private slots:
    void ShowContextMenu(const QPoint &pos);
    void dezoomer();
    void dezoomerAjuste();

signals:
    void clic();
    void positionSouris(const QPointF &, bool);
    void mwEffacerPics(bool fitPics = true);
    void mwEnregistrerMesure();
    void mwRechargerMesure();
    void mwMarges();
    void mwSmooth();
    void mwBornesCanalisation();
};

bool verifier(int amplitude, int pas);

#endif // DIALOG_CANALISATION_H
