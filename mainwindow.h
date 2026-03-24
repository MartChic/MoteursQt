#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QtCharts/QChartView>
#include <QLabel>
#include <QLineSeries>
#include "listecourriel.h"
#include "dialog_canalisation.h"
#include "fenetrespectre.h"
#include "dialog_image.h"

namespace Ui {
class MainWindow;
}

class QLineEdit;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void changePoints();
    int skip = 0;
    long ymax = 10;
    QLabel *labelStat = new QLabel("live time: \nreal time: ");
    QLineSeries *spectre = new QLineSeries;
    // void switchDisabled(bool);

signals:
    void valueChanged();
    void mainWindowClosed();
    void pointRetire();
    void sigDeplacement();
    void deplacementTermine();
    void fsStop();

private slots:
    void on_IDC_BOUTONPHI_clicked();
    void on_IDC_BOUTONTHETA_clicked();
    void on_IDC_BOUTONPSI_clicked();
    void on_IDC_BOUTONZ_clicked();
    int DeplacePhi();
    int DeplaceTheta();
    int DeplacePsi();
    int DeplaceZ();
    int Validate(QString str);
    void on_IDC_PHI_returnPressed();
    void on_IDC_THETA_returnPressed();
    void on_IDC_PSI_returnPressed();
    void on_IDC_Z_returnPressed();
    void on_boutonImage_clicked();
    void on_boutonCanalisation_clicked();
    void updateListe();
    void updateAngles();
    void updateAnglesCamera();
    void celluleModifiee(int row, int);
    void OnComboIndexChanged(int index);
    void celluleChangee();
    void mailSent(QString);
    void boutonArretClic();
    void on_boutonLumiere_clicked();
    void on_boutonStop_clicked();
    void dialogImageFerme();
    void onTableEchantillonsSectionDoubleClicked(int row);
    void onTableEchantillonsSectionClicked(QPoint point);
    void on_tableEchantillons_cellDoubleClicked(int row, int column);
    void mesurerListe(int premier=0, bool seul=false);
    void on_boutonRotation_clicked();
    int on_boutonZero_clicked(bool exit = false);
    void windowFinDeplacement();
    void windowDebutDeplacement(QString, int);
    void on_boutonSpectre_clicked();
    void fenetreSpectreFermee();
    void ecrireListeMesures(bool nom=true);
    void lireListeMesures();
    void effacerListe();
    void ajoutePoint();
    void ajouterAdresse(QString);
    void ShowContextMenuPHI();
    void ShowContextMenuTHETA();
    void ShowContextMenuPSI();
    void ShowContextMenuZ();
    void on_boutonReglages_clicked();
    void english();
    void francais();
    void angleChange(int, int);
    void dialogCanalisationFerme();
    void valeurRotation(int);

    void on_editCourriel_editingFinished();

private:
    QLineEdit *IDC_PHI;
    Ui::MainWindow *ui;
    Dialog_canalisation *can = nullptr;
    dialog_image *im = nullptr;
    fenetreSpectre *fs = nullptr;
    int angleInit;
    QAbstractAxis *axe;
    void writeParam();
    QString chargeMesuree = "";
    long spectreADC[1024] = { };
    int pointActuel;
    listeCourriel *listeAdresses = new listeCourriel();
    void changeNomSiFichierExiste(QFileInfo*, int);
    QFileInfo *fichier = new QFileInfo;
    QString destinataire;
    void bougerGoniometre(double phi, double psi, double z);
    // int tempsEcoule;

protected:
    void closeEvent(QCloseEvent *event);
};

void IntegreCourant(int intFluence, int type);

#endif // MAINWINDOW_H
