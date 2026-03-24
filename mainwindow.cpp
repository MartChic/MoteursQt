#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "dialog_nomfichier.h"
#include "dialog_image.h"
#include "parametres.h"
#include "dialog_canalisation.h"
#include "arduino.h"
#include "mcblibusb.h"
#include "globales.h"
#include "smtp.h"

extern arduino *ard;
extern MCBlibusb *MCB;

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    int i, j;

    ui->setupUi(this);
    ui->valeurPhi->setText(toString(angle.PHI/100.0, 2)+"°");
    ui->valeurTheta->setText(toString(angle.THETA/100.0, 2)+"°");
    ui->valeurPsi->setText(toString(angle.PSI/100.0, 2)+"°");
    ui->valeurZ->setText(toString(angle.Z/100.0, 2)+" mm");
    ui->IDC_PHI->setFocus();
    ui->tableEchantillons->setColumnWidth(2,55);
    ui->tableEchantillons->setColumnWidth(3,55);
    ui->tableEchantillons->setColumnWidth(4,72);
    ui->tableEchantillons->setColumnWidth(5,47);
    ui->tableEchantillons->setColumnWidth(6,55);
    ui->tableEchantillons->setColumnWidth(7,160);

    if(g.langue=="EN") english();

    for(i=0; i<ui->tableEchantillons->columnCount(); i++)
    {
        for(j=0; j<ui->tableEchantillons->rowCount(); j++)
        {
            QTableWidgetItem *item = new QTableWidgetItem();
            item->setFlags(item->flags() ^ Qt::ItemIsEditable);
            ui->tableEchantillons->setItem(i, j, item);
        }
    }

    ui->editCourriel->setCompleter(listeAdresses->fileEditCompleter);

    connect(ui->boutonDemarrer, SIGNAL(clicked()), SLOT(mesurerListe()));
    connect(ui->tableEchantillons->verticalHeader(), SIGNAL(sectionDoubleClicked(int)),
            SLOT(onTableEchantillonsSectionDoubleClicked(int)));
    connect(ui->tableEchantillons->verticalHeader(), SIGNAL(customContextMenuRequested(QPoint)),
            SLOT(onTableEchantillonsSectionClicked(QPoint)));
    connect(ui->tableEchantillons, SIGNAL(cellChanged(int,int)), this, SLOT(celluleModifiee(int,int)));
    connect(ard, SIGNAL(debutDeplacement(QString,int)), this, SLOT(windowDebutDeplacement(QString,int)));
    connect(ard, SIGNAL(valueChanged(int,int)), this, SLOT(angleChange(int,int)));
    connect(ard, SIGNAL(valeurRotation(int)), this, SLOT(valeurRotation(int)));
    connect(ard, SIGNAL(finDeplacement()), this, SLOT(windowFinDeplacement()));
    connect(listeAdresses->fileEditCompleter, SIGNAL(activated(QString)),
            listeAdresses, SLOT(reglerAdresse(QString)));

    ui->tableEchantillons->setContextMenuPolicy(Qt::CustomContextMenu);
    ui->tableEchantillons->verticalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);

    QObject::connect(ui->tableEchantillons, &QTableWidget::customContextMenuRequested, this, [this](){
        QMenu *menu = new QMenu;

        auto a = menu->addAction("Enregistrer la liste");
        auto b = menu->addAction("Charger une liste");
        auto c = menu->addAction("Tout effacer");
        auto d = menu->addAction("Ajouter un point");

        QObject::connect(a, &QAction::triggered, this, [this, menu, a](){
            a->deleteLater();
            menu->deleteLater();
            ecrireListeMesures();
        });

        QObject::connect(b, &QAction::triggered, this, [this, menu, b](){
            b->deleteLater();
            menu->deleteLater();
            lireListeMesures();
        });
        QObject::connect(c, &QAction::triggered, this, [this, menu, c](){
            c->deleteLater();
            menu->deleteLater();
            effacerListe();
        });
        QObject::connect(d, &QAction::triggered, this, [this, menu, d](){
            d->deleteLater();
            menu->deleteLater();
            ajoutePoint();
        });

        menu->exec(QCursor::pos());
        menu->clear();
    });

    ui->IDC_BOUTONPHI->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->IDC_BOUTONPHI, SIGNAL(customContextMenuRequested(const QPoint &)),
            this, SLOT(ShowContextMenuPHI()));

    ui->IDC_BOUTONTHETA->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->IDC_BOUTONTHETA, SIGNAL(customContextMenuRequested(const QPoint &)),
            this, SLOT(ShowContextMenuTHETA()));

    ui->IDC_BOUTONPSI->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->IDC_BOUTONPSI, SIGNAL(customContextMenuRequested(const QPoint &)),
            this, SLOT(ShowContextMenuPSI()));

    ui->IDC_BOUTONZ->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(ui->IDC_BOUTONZ, SIGNAL(customContextMenuRequested(const QPoint &)),
            this, SLOT(ShowContextMenuZ()));

}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_IDC_BOUTONPHI_clicked() { DeplacePhi(); }
void MainWindow::on_IDC_BOUTONTHETA_clicked() { DeplaceTheta(); }
void MainWindow::on_IDC_BOUTONPSI_clicked() { DeplacePsi(); }
void MainWindow::on_IDC_BOUTONZ_clicked() { DeplaceZ(); }
void MainWindow::on_IDC_PHI_returnPressed() { DeplacePhi(); }
void MainWindow::on_IDC_THETA_returnPressed() { DeplaceTheta(); }
void MainWindow::on_IDC_PSI_returnPressed() { DeplacePsi(); }
void MainWindow::on_IDC_Z_returnPressed() { DeplaceZ(); }

int MainWindow::DeplacePhi()
{
    QString strDeplace = ui->IDC_PHI->text().toLatin1();
    double deplaceDouble = strDeplace.toDouble();
    if(qAbs(deplaceDouble)<0.01) return 0;

    if (Validate(strDeplace)!=0) {
        ui->IDC_PHI->selectAll();
        return 0;
    }

    if((angle.PHI/100.0+deplaceDouble > 275.0) || (angle.PHI/100.0+deplaceDouble < -75.0))
    {
        QMessageBox::information(nullptr, "Déplacement de Phi", "Déplacement impossible");
        return 0;
    }

    ard->deplace(strDeplace, "C");
    ui->IDC_PHI->setFocus();
    ui->IDC_PHI->selectAll();

    return 0;
}

int MainWindow::DeplaceTheta()
{
    QString deplace = ui->IDC_THETA->text().toLatin1();
    double deplaceDouble = deplace.toDouble();
    if(qAbs(deplaceDouble)<0.01) return 0;

    if (Validate(deplace)!=0) {
        ui->IDC_THETA->selectAll();
        return 0;
    }

    if((angle.THETA/100.0+deplaceDouble > 20.0) || (angle.THETA/100.0+deplaceDouble < -20.0))
    {
        QMessageBox::information(nullptr, "Déplacement de Thêta", "Déplacement impossible");
        return 0;
    }

    ard->deplace(deplace, "T");
    ui->IDC_THETA->setFocus();
    ui->IDC_THETA->selectAll();

    return 0;
}

int MainWindow::DeplacePsi()
{
    QString deplace = ui->IDC_PSI->text().toLatin1();
    if(qAbs(deplace.toDouble())<0.01) return 0;


    if (Validate(deplace)!=0) {
        ui->IDC_PSI->selectAll();
        return 0;
    }

    ard->deplace(deplace, "P");
    ui->IDC_PSI->setFocus();
    ui->IDC_PSI->selectAll();

    return 0;
}

int MainWindow::DeplaceZ()
{
    QString deplace = ui->IDC_Z->text().toLatin1();
    double deplaceDouble = deplace.toDouble();
    if(qAbs(deplaceDouble)<0.01) return 0;

    if (Validate(deplace)!=0) {
        ui->IDC_Z->selectAll();
        return 0;
    }

    if((angle.Z/100.0+deplaceDouble > 25.0) || (angle.Z/100.0+deplaceDouble < -1.0))
    {
        QMessageBox::information(nullptr, "Déplacement de Z", "Déplacement impossible");
        return 0;
    }

    ard->deplace(deplace, "Z");
    ui->IDC_Z->setFocus();
    ui->IDC_Z->selectAll();

    return 0;
}

int MainWindow::Validate(QString str)
{
    bool ok;
    str = QString::number(str.toDouble()*100);

    str.toInt(&ok);  //vérifie si str est un nombre avec max 2 décimales

    if(ok && str!="0")
        return 0;  //ok, seulement chiffres
    else
        return 1;
}

void MainWindow::on_boutonImage_clicked()
{
    ard->allumeLumiere();

    if (!im) im = new dialog_image(this);

    ui->boutonDemarrer->setDisabled(true);
    ui->boutonCanalisation->setDisabled(true);

    im->setWindowTitle("Caméra");
    im->move(400,50);

    im->start();
    im->show();
    im->raise();
    im->activateWindow();


    connect(this, SIGNAL(mainWindowClosed()), ard, SLOT(eteintLumiere()));
    connect(this, &QMainWindow::destroyed, im, &QWidget::deleteLater);
    connect(im, SIGNAL(dialogImageFerme()), this, SLOT(dialogImageFerme()));
    connect(im, SIGNAL(listeChangee()), this, SLOT(updateListe()));
}

void MainWindow::on_boutonCanalisation_clicked()
{
    if(!can) can = new Dialog_canalisation(this);
    can->setWindowTitle("Canalisation");
    can->setWindowFlags(Qt::Window);

    connect(this, SIGNAL(valueChanged()), can, SLOT(updateCanAngles()));
    connect(ard, SIGNAL(valueChanged(int, int)), can, SLOT(updateCanAngles()));
    connect(can, SIGNAL(adresseChangee(QString)), this, SLOT(ajouterAdresse(QString)));
    connect(can, SIGNAL(adresseReglee(QString)), listeAdresses, SLOT(reglerAdresse(QString)));
    connect(can, SIGNAL(destroyed()), this, SLOT(dialogCanalisationFerme()));

    disconnect(ui->boutonCanalisation, SIGNAL(clicked()), this, SLOT(on_boutonCanalisation_clicked()));
    connect(ui->boutonCanalisation, SIGNAL(clicked()), can, SLOT(showNormal()));

    can->move(g.positionFenetreCanalisation.x(), g.positionFenetreCanalisation.y());
    can->show();
    can->raise();
    can->activateWindow();
}

void MainWindow::dialogCanalisationFerme()
{
    connect(ui->boutonCanalisation, SIGNAL(clicked()), this, SLOT(on_boutonCanalisation_clicked()));
}

void MainWindow::writeParam()
{
    QFile param("C:/MoteursQt/moteursV2.ini");

    if(!param.open(QIODevice::WriteOnly)) {
        QMessageBox::information(nullptr, "Lecture de MoteursV2.ini", param.errorString());
    }
    else {
        param.write("[Arduino Port]\n");
        param.write(g.ArduinoPort.toUtf8()+"\n");
        param.write("[PHI]\n");
        param.write(QString::number(angle.PHI).toUtf8()+"\n");
        param.write("[THETA]\n");
        param.write(QString::number(angle.THETA).toUtf8()+"\n");
        param.write("[PSI]\n");
        param.write(QString::number(angle.PSI).toUtf8()+"\n");
        param.write("[Z]\n");
        param.write(QString::number(angle.Z).toUtf8()+"\n");
        param.write("[CentreX]\n");
        param.write(QString::number(g.centreX).toUtf8()+"\n");
        param.write("[CentreY]\n");
        param.write(QString::number(g.centreY).toUtf8()+"\n");
        param.write("[Position fenêtre Canalisation]\n");
        param.write(QString::number(g.positionFenetreCanalisation.x()).toUtf8()+"\n");
        param.write(QString::number(g.positionFenetreCanalisation.y()).toUtf8()+"\n");
        param.write("[Facteur de charge]\n");
        param.write(QString::number(static_cast<int>(g.facteurCharge)).toUtf8()+"\n");
        param.write("[Facteur de conversion pixel-mm]\n");
        param.write(QString::number(g.mmPixel).toUtf8()+"\n");
        param.write("[Langue]\n");
        param.write(g.langue.toUtf8()+"\n");
        param.write("[Dernier répertoire utilisé]\n");
        param.write(g.dernierRepertoire.toUtf8()+"\n");
        param.write("[Initialisation Phi]\n");
        param.write(g.initialisationPhi.toUtf8()+"\n");
        param.write("[Répertoire Python]\n");
        param.write(g.pythonPath.toUtf8()+"\n");
        param.write("[Répertoire Scripts Python]\n");
        param.write(g.pythonScriptPath.toUtf8()+"\n");
        param.write("[Petit rayon]\n");
        param.write(QString::number(g.rayonPetit).toUtf8()+"\n");
        param.write("[Gros rayon]\n");
        param.write(QString::number(g.rayonGros).toUtf8()+"\n");
    }

    param.close();

    return;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if(on_boutonZero_clicked(true) == 2)
    {
        event->ignore();
        return;
    }

    ard->eteintLumiere();
    writeParam();
    listeAdresses->ecrireAdresses();
    QSettings settings;
    settings.setValue("mainWindowGeometry", saveGeometry());
    settings.setValue("mainWindowState", saveState());

//    serialPort->write("F0");  // ouvre la coupe Faraday

    event->accept();
    QMainWindow::closeEvent(event);
    delete ui;
}

void MainWindow::updateAngles()
{
    writeParam();

    ui->IDC_BOUTONPHI->setDisabled(false);
    ui->IDC_BOUTONPSI->setDisabled(false);
    ui->IDC_BOUTONTHETA->setDisabled(false);
    ui->IDC_BOUTONZ->setDisabled(false);
    ui->IDC_PHI->setDisabled(false);
    ui->IDC_PSI->setDisabled(false);
    ui->IDC_THETA->setDisabled(false);
    ui->IDC_Z->setDisabled(false);

    ui->valeurPhi->setText(toString(angle.PHI/100.0, 2)+"°");
    ui->valeurTheta->setText(toString(angle.THETA/100.0, 2)+"°");
    ui->valeurPsi->setText(toString(angle.PSI/100.0, 2)+"°");
    ui->valeurZ->setText(toString(angle.Z/100.0, 2)+" mm");
    emit valueChanged();
    ui->IDC_PHI->setFocus();
}

void MainWindow::angleChange(int moteur, int deplacement)
{
    switch(moteur)
    {
    case 1:
        angle.PHI = angleInit+deplacement;
        ui->valeurPhi->setText(toString(angle.PHI/100.0, 2)+"°");
        break;
    case 2:
        angle.THETA = angleInit+deplacement;
        ui->valeurTheta->setText(toString(angle.THETA/100.0, 2)+"°");
        break;
    case 3:
        angle.PSI = (angleInit+deplacement) % 36000;
        ui->valeurPsi->setText(toString(angle.PSI/100.0, 2)+"°");
        break;
    case 4:
        angle.Z = angleInit+deplacement;
        ui->valeurZ->setText(toString(angle.Z/100.0, 2)+" mm");
        break;
    }
}

void MainWindow::valeurRotation(int valeur)
{
    angle.PSI = (angle.PSI+valeur) % 36000;
    ui->valeurPsi->setText(toString(angle.PSI/100.0, 2)+"°");
}

void MainWindow::windowDebutDeplacement(QString deplacementDemande, int moteurEnDeplacement)
{
    switch (moteurEnDeplacement) {
    case 1:
        ui->IDC_PHI->setText(deplacementDemande);
        angleInit = angle.PHI;
        break;
    case 2:
        ui->IDC_THETA->setText(deplacementDemande);
        angleInit = angle.THETA;
        break;
    case 3:
        ui->IDC_PSI->setText(deplacementDemande);
        angleInit = angle.PSI;
        break;
    case 4:
        ui->IDC_Z->setText(deplacementDemande);
        angleInit = angle.Z;
        break;
    }

    ui->IDC_BOUTONPHI->setDisabled(true);
    ui->IDC_BOUTONPSI->setDisabled(true);
    ui->IDC_BOUTONTHETA->setDisabled(true);
    ui->IDC_BOUTONZ->setDisabled(true);
    ui->IDC_PHI->setDisabled(true);
    ui->IDC_PSI->setDisabled(true);
    ui->IDC_THETA->setDisabled(true);
    ui->IDC_Z->setDisabled(true);
    ui->boutonReglages->setDisabled(true);
    ui->boutonRotation->setDisabled(true);
    ui->boutonLumiere->setDisabled(true);
    ui->boutonImage->setDisabled(true);
    ui->boutonDemarrer->setDisabled(true);
    ui->boutonCanalisation->setDisabled(true);
    ui->boutonZero->setDisabled(true);
    ui->boutonSpectre->setDisabled(true);
    // setDisabled(true);
}

void MainWindow::windowFinDeplacement()
{
    ui->IDC_BOUTONPHI->setDisabled(false);
    ui->IDC_BOUTONPSI->setDisabled(false);
    ui->IDC_BOUTONTHETA->setDisabled(false);
    ui->IDC_BOUTONZ->setDisabled(false);
    ui->IDC_PHI->setDisabled(false);
    ui->IDC_PSI->setDisabled(false);
    ui->IDC_THETA->setDisabled(false);
    ui->IDC_Z->setDisabled(false);
    ui->boutonReglages->setDisabled(false);
    ui->boutonRotation->setDisabled(false);
    ui->boutonLumiere->setDisabled(false);
    ui->boutonImage->setDisabled(false);
    ui->boutonDemarrer->setDisabled(false);
    ui->boutonCanalisation->setDisabled(false);
    ui->boutonRotation->setDisabled(false);
    ui->boutonZero->setDisabled(false);
    ui->boutonSpectre->setDisabled(false);
    // setDisabled(false);

    writeParam();
}

void MainWindow::on_boutonLumiere_clicked()
{
    if(!ui->boutonLumiere->isChecked())
    {
        ard->allumeLumiere();
        ui->boutonLumiere->setChecked(true);
    }
    else
    {
        ard->eteintLumiere();
        ui->boutonLumiere->setChecked(false);
    }
}

void MainWindow::on_boutonStop_clicked()
{
    ard->stop();
    MCB->stop();

    g.stop = true;
}

void MainWindow::dialogImageFerme()
{
    ard->eteintLumiere();

    ui->boutonImage->setDisabled(false);
    ui->boutonImage->setChecked(false);
    ui->boutonDemarrer->setDisabled(false);
    ui->boutonCanalisation->setDisabled(false);

    writeParam();
    ecrireListeMesures(false);
}

void MainWindow::updateListe()
{
    disconnect(ui->tableEchantillons, SIGNAL(cellChanged(int, int)), this, SLOT(celluleModifiee(int, int)));

    if(g.numpoint > ui->tableEchantillons->rowCount())
        for(int k=0; k<=g.numpoint-ui->tableEchantillons->rowCount(); k++)
            ui->tableEchantillons->insertRow(ui->tableEchantillons->rowCount());
    if(g.numpoint < ui->tableEchantillons->rowCount() && g.numpoint > 7)
        ui->tableEchantillons->removeRow(ui->tableEchantillons->rowCount());

    int i, j;

    QComboBox *comboType = new QComboBox;
    comboType->addItem("µC");
    comboType->addItem("min");

    for(i=0; i<g.numpoint; i++)
    {
        for(j=0; j<ui->tableEchantillons->columnCount(); j++)
        {
            QTableWidgetItem *item = new QTableWidgetItem();
            item->setFlags(item->flags() | Qt::ItemIsEditable);
            ui->tableEchantillons->setItem(i, j, item);
        }
        QComboBox *comboType = new QComboBox;
        QCheckBox *checkRotation = new QCheckBox;
        comboType->addItem("µC");
        comboType->addItem("min");
        comboType->setProperty("row", i);
        comboType->setCurrentIndex(mesures[i+1].type);
        if(mesures[i+1].rotationContinue==2) checkRotation->setCheckState(Qt::Checked);
        ui->tableEchantillons->setCellWidget(i, 5, comboType);
        ui->tableEchantillons->setCellWidget(i, 6, checkRotation);
        connect(comboType, QOverload<int>::of(&QComboBox::currentIndexChanged),
            [=](int index){
                mesures[i+1].type = index;
                ecrireListeMesures(false);
        });
        connect(checkRotation, QOverload<Qt::CheckState>::of(&QCheckBox::checkStateChanged),
            [=](int index){
                mesures[i+1].rotationContinue = index;
                ecrireListeMesures(false);
        });
    }

    for(i=0; i<g.numpoint; i++)
    {
        ui->tableEchantillons->item(i,0)->setText(mesures[i+1].nomFichier);
        ui->tableEchantillons->item(i,0)->setToolTip(mesures[i+1].nomFichier);
        ui->tableEchantillons->item(i,1)->setText(toString(mesures[i+1].pointsmesure.x(), 1));
        ui->tableEchantillons->item(i,2)->setText(toString(mesures[i+1].pointsmesure.y(), 1));
        ui->tableEchantillons->item(i,3)->setText(toString(mesures[i+1].phi, 2));
        ui->tableEchantillons->item(i,4)->setText(QString::number(mesures[i+1].charge));
        ui->tableEchantillons->item(i,7)->setText(QDir::toNativeSeparators(mesures[i+1].repertoire));
        ui->tableEchantillons->item(i,7)->setToolTip(mesures[i+1].repertoire);
    }

    connect(ui->tableEchantillons, SIGNAL(cellChanged(int, int)), this, SLOT(celluleModifiee(int, int)));
}

void MainWindow::onTableEchantillonsSectionDoubleClicked(int row)
{
    if(row+1>g.numpoint)
    {
        ajoutePoint();
        return;
    }

    int i;
    g.numpoint--;

    if(g.numpoint != 0)
    {
        for(i=row+1; i<=g.numpoint; i++)
        {
            mesures[i] = mesures[i+1];
        }
    }

    disconnect(ui->tableEchantillons, SIGNAL(cellChanged(int, int)), this, SLOT(celluleModifiee(int, int)));

    for(i=0; i<ui->tableEchantillons->columnCount(); i++)
    {
        ui->tableEchantillons->setItem(g.numpoint, i, new QTableWidgetItem(""));
        QTableWidgetItem *item = new QTableWidgetItem();
        item->setFlags(item->flags() ^ Qt::ItemIsEditable);
        ui->tableEchantillons->setItem(g.numpoint, i, item);
    }
    ui->tableEchantillons->removeCellWidget(g.numpoint, 5);
    ui->tableEchantillons->removeCellWidget(g.numpoint, 6);

    updateListe();
}

void MainWindow::updateAnglesCamera()
{
    ui->valeurPsi->setText(toString(angle.PSI/100.0, 2)+"°");
    ui->valeurZ->setText(toString(angle.Z/100.0, 2)+" mm");
}

void MainWindow::on_tableEchantillons_cellDoubleClicked(int row, int column)
{
    Q_UNUSED(column)

    if(row+1>g.numpoint) return;

    connect(ui->tableEchantillons, SIGNAL(cellChanged(int,int)), this, SLOT(celluleModifiee(int,int)));
}

void MainWindow::OnComboIndexChanged(int index)
{
    QComboBox* combo = qobject_cast<QComboBox*>(sender());

    int row = combo->property("row").toInt();

    mesures[row+1].type = index;
    ui->tableEchantillons->removeCellWidget(row, 5);
    updateListe();
}

void MainWindow::celluleModifiee(int row, int )
{
    mesures[row+1].nomFichier = ui->tableEchantillons->item(row, 0)->text();
    mesures[row+1].pointsmesure = QPointF(ui->tableEchantillons->item(row, 1)->text().toDouble(),
                                          ui->tableEchantillons->item(row, 2)->text().toDouble());
    mesures[row+1].phi = ui->tableEchantillons->item(row, 3)->text().toDouble();
    mesures[row+1].charge = ui->tableEchantillons->item(row, 4)->text().toDouble();
    mesures[row+1].repertoire = QDir(ui->tableEchantillons->item(row, 7)->text()).absolutePath();

    disconnect(ui->tableEchantillons, SIGNAL(cellChanged(int, int)), this, SLOT(celluleModifiee(int, int)));
    updateListe();
    ecrireListeMesures(false);
}

void MainWindow::mesurerListe(int premier, bool seul)
{
    int dernier;
    ecrireListeMesures(false);
    qDebug() << "Démarrer liste de mesures";

    if(seul==true) dernier = premier+1;
    else dernier = g.numpoint;

    int i, k;
    double rayon = 0.0;
    double anglePSI = 0.0;
    double anglePHI = 0.0;
    double angleTHETA = 0.0;
    QString repertoire;
    int type;
    QString stringDepl = "0";
    QByteArray line = "";

    g.stop = false;
    QStringList files;

    qDebug() << QString::number(g.numpoint)+" fichiers à mesurer";

    for(i=0; i<g.numpoint; i++)
    {
        if(QString::number(mesures[i+1].charge)=="0" || mesures[i+1].nomFichier=="")
        {
            QMessageBox message;
            message.setText("Tableau incomplet.");
            message.exec();
            return;
        }
    }

    for(i=premier; i<dernier; i++)
    {
        if(!mesures[i+1].nomFichier.endsWith(".dat")) mesures[i+1].nomFichier+=".dat";

        fichier->setFile(mesures[i+1].repertoire+"/"+mesures[i+1].nomFichier);
        changeNomSiFichierExiste(fichier, i);
    }

    ecrireListeMesures(false);

    if(!fs) fs = new fenetreSpectre(this);
    fs->move(600,200);
    fs->boutonStart->hide();
    fs->boutonClear->hide();
    fs->boutonEnregistrer->hide();
    fs->boutonMesurer->hide();
    fs->setModal(true);
    fs->show();
    fs->raise();
    fs->activateWindow();

    connect(fs->boutonStop, SIGNAL(clicked()), this, SLOT(boutonArretClic()));

    g.monitorerCourant = true;

    for(i=premier; i<dernier; i++)
    {
        repertoire = mesures[i+1].repertoire;
        g.nomFichier = mesures[i+1].nomFichier;
        rayon = mesures[i+1].pointsmesure.x();
        anglePSI = mesures[i+1].pointsmesure.y();
        anglePHI = mesures[i+1].phi;
        angleTHETA = mesures[i+1].theta;
        type = mesures[i+1].type;
        if(mesures[i+1].rotationContinue==2) g.rotationContinue = true;
        g.charge = (mesures[i+1].charge);
        line = "";
        stringDepl = "0";
        QString description = "";
        QString adresseTemp = "";
        QStringList listeStat = {"", ""};
        QString liveTime, realTime;
        ymax = 10;
        pointActuel = i;
        // tempsEcoule = 0;

        skip = 0;

        if(!QDir(repertoire).exists()) QDir().mkdir(repertoire);

        QFileInfo fichier(repertoire+"/"+g.nomFichier);
        QFile *fichierSpectre = new QFile(fichier.absoluteFilePath(), this);

        fs->spectreGraph->setTitle("<center>"+g.nomFichier+"</center><br> ");

        ui->tableEchantillons->selectRow(i);

        bougerGoniometre(anglePHI, anglePSI, rayon);

        if(skip!=0)
        {
            if(skip==1) g.stop = false;
            else g.stop = true;
            delete fichierSpectre;
            break;
        }

        ui->boutonImage->setDisabled(true);
        ui->boutonLumiere->setDisabled(true);
        ui->boutonDemarrer->setDisabled(true);
        ui->boutonCanalisation->setDisabled(true);
        ui->boutonSpectre->setDisabled(true);
        ui->boutonZero->setDisabled(true);
        ui->boutonRotation->setDisabled(true);

        description = "%% Date: "+QDate::currentDate().toString("dd-MM-yyyy").toLatin1()+"\n"+
                      "%% Heure de départ: "+QTime::currentTime().toString("hh:mm:ss").toLatin1()+"\n";
        if(type==0) description += "%% Charge réglée: "+QString::number(g.charge).toLatin1()+" µC\n";

        MCB->stop();
        fs->effacer("RBS");

        if(g.rotationContinue) ard->rotation();
        // QThread::sleep(10000);

        // ard->ouvreCoupeFaraday();

        QElapsedTimer temps;
        temps.start();

        qDebug() << g.nomFichier+" : acquisition démarrée";
        MCB->start();

        connect(ard, SIGNAL(valeurIntegration(char,QString)), fs, SLOT(chartUpdate(char,QString)));
        connect(ard, SIGNAL(finIntegration(char,QString)), fs, SLOT(fenetreFinIntegration(char,QString)));

        if(type==0) fs->lancerMesure('I', g.charge);
        else fs->lancerMesure('Q', g.charge);  /********************************************************/

        disconnect(ard, SIGNAL(valeurIntegration(char,QString)), fs, SLOT(chartUpdate(char,QString)));
        disconnect(ard, SIGNAL(finIntegration(char,QString)), fs, SLOT(fenetreFinIntegration(char,QString)));

        if(skip!=0)
        {
            qDebug() << "skip";
            if(skip==1) g.stop = false;
            else g.stop = true;
        }

        MCB->stop();

        listeStat = MCB->spec(spectreADC);

        if(listeStat.count()>=2)
        {
            liveTime = QString::number(listeStat.at(0).toDouble(), 'f', 2);
            realTime = QString::number(listeStat.at(1).toDouble(), 'f', 2);
        }

        description += "%% Heure de fin: "+QTime::currentTime().toString("hh:mm:ss").toLatin1()+"\n"
                    + "%% Phi: "+QString::number(anglePHI)+"°\n"
                    + "%% Psi: "+QString::number(anglePSI)+"°\n"
                    + "%% Theta: "+QString::number(angleTHETA)+"°\n"
                    + "%% Z: "+QString::number(rayon)+" mm\n"
                    + "%% Charge mesurée: "
                    + QString::number(g.chargeMesuree.toDouble()/g.facteurCharge, 'f', 3).toLatin1()+" µC\n"
                    + "%% Courant moyen: "
                    + QString::number(g.chargeMesuree.toDouble()/g.facteurCharge/temps.elapsed()*1e6, 'f', 1)
                    +" nA\n";

        description += "%% Live time : "+liveTime+" s\n"
                    + "%% Real time : "+realTime+" s\n"
                    + "\n";
        qDebug() << description;

        bool ok = fichierSpectre->open(QIODevice::WriteOnly);
        if(!ok)
        {
            QMessageBox msgBox;
            msgBox.setText("Impossible d'ouvrir """ + fichierSpectre->fileName() + """.");
            msgBox.exec();
        }

        fichierSpectre->write(description.toLatin1());
        for(k=0; k<=1023; k++)
                fichierSpectre->write(QString::number(k).toLatin1()+" "+
                                      QString::number(spectreADC[k]).toLatin1()+" "+"\n");
        fichierSpectre->close();

        files.clear();
        files.append(fichier.absoluteFilePath());
        qDebug() << fichier.absoluteFilePath();

        QPixmap p = fs->chartV->grab();
        QOpenGLWidget *glWidget  = fs->chartV->findChild<QOpenGLWidget*>();
        if(glWidget){
            QPainter painter(&p);
            QPoint d = glWidget->mapToGlobal(QPoint())-fs->chartV->mapToGlobal(QPoint());
            painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            painter.drawImage(d, glWidget->grabFramebuffer());
            painter.end();
        }
        p.save("c:/MoteursQt/graphique.png", "PNG");
        files.append("c:/MoteursQt/graphique.png");

        adresseTemp = ui->editCourriel->text();

        QStringList listeDestinataires = adresseTemp.split(u',', Qt::SkipEmptyParts);
        for(int j=0; j<listeDestinataires.size(); j++) {
            destinataire = listeDestinataires.at(j).simplified();
            if(listeAdresses->valideCourriel(destinataire))
            {
                qDebug() << "destinataire" << j << destinataire;
                Smtp* smtp = new Smtp("Tandetron.RBS@gmail.com", g.mdpGoogle, "smtp.gmail.com", 465);
                if(!files.isEmpty())
                       smtp->sendMail("Tandetron.RBS@gmail.com", destinataire, fichier.fileName(), description, files);
                else
                       smtp->sendMail("Tandetron.RBS@gmail.com", destinataire, "Progression", "Corps du message");
            }
        }

        if(g.stop)
        {
            g.stop = false;
            break;
        }
    }

    g.monitorerCourant = false;

    disconnect(fs->boutonStop, SIGNAL(clicked()), this, SLOT(boutonArretClic()));

    ui->tableEchantillons->setDisabled(false);
    ui->boutonImage->setEnabled(true);
    ui->boutonLumiere->setEnabled(true);
    ui->boutonDemarrer->setEnabled(true);
    ui->boutonCanalisation->setEnabled(true);
    ui->boutonZero->setEnabled(true);
    ui->boutonRotation->setEnabled(true);
    ui->boutonSpectre->setEnabled(true);
    fs->boutonStart->show();
    fs->boutonClear->show();
    fs->boutonEnregistrer->show();
    fs->boutonMesurer->show();
}

void MainWindow::celluleChangee()
{
    updateListe();
}

void MainWindow::mailSent(QString test)
{
    qDebug() << "Mail sent: " << test;
}

void MainWindow::on_boutonRotation_clicked()
{
    if(!ard->isOpen()) return;

    windowDebutDeplacement("0", 3);
    ui->boutonRotation->setDisabled(true);
    ui->boutonDemarrer->setDisabled(false);

    angleInit = angle.PSI;
    ard->rotation();
}

int MainWindow::on_boutonZero_clicked(bool exit)
{

    if(angle.PHI==0 && angle.THETA == 0 && angle.PSI == 0 && angle.Z== 0) return 1;

    QMessageBox::StandardButton reponse;

    QString question;
    if(g.langue=="EN") question = "Move motors back to zero?";
    else question = "Remettre les moteurs à zéro ?";

    if(exit)
    {
        reponse = QMessageBox::question(this, "Quitter", question,
                                      QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel, QMessageBox::Cancel);
    }
    else {
        reponse = QMessageBox::question(this, "Moteurs", question,
                                      QMessageBox::Yes|QMessageBox::Cancel, QMessageBox::Cancel);
    }

    if(reponse == QMessageBox::Yes)
    {
        ard->deplace(QString::number(-angle.PHI/100.0), "C");
        ard->deplace(QString::number(-angle.THETA/100.0), "T");
        if(abs(angle.PSI)<18000) {
            ard->deplace(QString::number(-angle.PSI/100.0), "P");
        }
        else {
            if(angle.PSI>0) ard->deplace(QString::number(360-angle.PSI/100.0), "P");
            else ard->deplace(QString::number(-(360+angle.PSI/100.0)), "P");
        }
        ard->deplace(QString::number(-angle.Z/100.0), "Z");
        return 0;
    }

    if(reponse == QMessageBox::No) return 1;

    return 2;
}

void MainWindow::on_boutonSpectre_clicked()
{
    fenetreSpectre fens;

    fens.initialisation();

    connect(&fens, SIGNAL(fermetureFenetreSpectre()), this, SLOT(fenetreSpectreFermee()));
    ui->boutonSpectre->setDisabled(true);

    fens.exec();
}

void MainWindow::fenetreSpectreFermee()
{
    ui->boutonSpectre->setEnabled(true);
}

void MainWindow::boutonArretClic()
{
    ard->pause();
    MCB->stop();
    fs->tempsEcoule += fs->timer->interval() - fs->timer->remainingTime();
    int tempsRestant = fs->timer->remainingTime();
    fs->timer->stop();

    QString question;
    QMessageBox questionStop;

    if((pointActuel+1)<g.numpoint)
    {
        question = "Passer à l'échantillon suivant ?";
        if(g.langue=="EN") question = "Skip this sample?";
        questionStop.setStandardButtons(QMessageBox::Yes|QMessageBox::No|QMessageBox::Cancel);
    }
    else
    {
        question = "Arrêter ?";
        if(g.langue=="EN") question = "Stop?";
        questionStop.setStandardButtons(QMessageBox::Yes|QMessageBox::Cancel);
    }

    questionStop.setWindowTitle("Stop");
    questionStop.setText(question);
    questionStop.setDefaultButton(QMessageBox::Cancel);

    int ret = questionStop.exec();
    qDebug() << "réponse" << ret;

    if(ret==QMessageBox::Cancel) {
        MCB->start();
        ard->pause();
        fs->timer->start(tempsRestant);
        fs->tempsTotal.restart();
        skip = 0;
    }
    if(ret==QMessageBox::Yes) {
        skip = 1;
        ard->pause();
        ard->stop();
    }
    if(ret==QMessageBox::No) {
        skip = 2;
        ard->pause();
        ard->stop();
    }
}

void MainWindow::ecrireListeMesures(bool name)
{
    QString filename;

    if(name==false) filename = g.repertoire+"/listeMesures.ini";
    else {
        filename = QFileDialog::getSaveFileName(this,
            tr("Enregistrer le spectre"), "",
            tr("*.ini;;Tous les fichiers (*)"));
    }

    QFile liste(filename);

    if(!liste.open(QIODevice::WriteOnly)) {
        QMessageBox::information(nullptr, "Lecture de listeMesures.ini", liste.errorString());
    }
    else {
        for(int i=1; i<=g.numpoint; i++)
        {
            liste.write(mesures[i].nomFichier.toUtf8()+" | ");
            liste.write(toString(mesures[i].pointsmesure.x(),2).toUtf8()+" | ");
            liste.write(toString(mesures[i].pointsmesure.y(),2).toUtf8()+" | ");
            liste.write(toString(mesures[i].phi,2).toUtf8()+" | ");
            liste.write(toString(mesures[i].charge,2).toUtf8()+" | ");
            liste.write(QString::number(mesures[i].type).toUtf8()+" | ");
            liste.write(QString::number(mesures[i].rotationContinue).toUtf8()+" | ");
            liste.write(mesures[i].repertoire.toUtf8()+"\n");
        }
    }

    liste.close();
}

void MainWindow::lireListeMesures()
{
    QString filename;

    QFileDialog ouvrirFichier(this);
    ouvrirFichier.setFileMode(QFileDialog::AnyFile);
    ouvrirFichier.setNameFilter("*.ini;;*.*");
    ouvrirFichier.setFileMode(QFileDialog::ExistingFile);
    if(ouvrirFichier.exec())
        filename = ouvrirFichier.selectedFiles().at(0);
    else return;

    QFile liste(filename);

    if(!liste.open(QIODevice::ReadOnly)) {
        QMessageBox::information(nullptr, "Lecture de listeMesures.ini", liste.errorString());
    }
    else
    {
        g.numpoint = 0;
        QString ligne;
        QStringList contenu;

        while(!liste.atEnd())
        {
            ligne = liste.readLine();
            g.numpoint++;
            contenu = QStringList(ligne.split('|'));
            mesures[g.numpoint].nomFichier = contenu.at(0).simplified();
            mesures[g.numpoint].pointsmesure = QPointF(contenu.at(1).simplified().toDouble(),
                                                       contenu.at(2).toDouble());
            mesures[g.numpoint].phi = contenu.at(3).simplified().toDouble();
            mesures[g.numpoint].charge = contenu.at(4).simplified().toDouble();
            mesures[g.numpoint].type = contenu.at(5).simplified().toInt();
            mesures[g.numpoint].rotationContinue = contenu.at(6).simplified().toInt();
            mesures[g.numpoint].repertoire = contenu.at(7).simplified();
        }
        updateListe();
    }

    liste.close();
}

void MainWindow::effacerListe()
{
    g.numpoint = 0;
    ui->tableEchantillons->clearContents();
}

void MainWindow::ajoutePoint()
{
    g.numpoint++;

    Dialog_nomFichier dlgNF(this);

    dlgNF.setWindowTitle("Échantillon #"+QString::number(g.numpoint));
    if(!dlgNF.exec())
    {
        g.numpoint--;
        return;
    }

    ecrireListeMesures(false);
    updateListe();
}

void MainWindow::ajouterAdresse(QString adresseTemp)
{
    if(listeAdresses->valideCourriel(adresseTemp) || adresseTemp=="") g.courriel = adresseTemp;
}

void MainWindow::ShowContextMenuPHI()
{
    QMenu contextMenu(this);

    QAction action1("Remettre la valeur de Phi à zéro", this);
    QAction action2("Réinitialiser Phi", this);

    connect(&action1, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Phi", "Remettre la valeur de Phi à zéro ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            angle.PHI = 0;
            updateAngles();
        }
    });
    connect(&action2, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Phi", "Réinitialiser Phi ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            ard->deplace("270", "C");
            ard->deplace(g.initialisationPhi, "C"); }
            angle.PHI = 0;
            updateAngles();
    });

    contextMenu.addAction(&action1);
    contextMenu.addAction(&action2);

    contextMenu.exec(QCursor::pos());
}

void MainWindow::ShowContextMenuTHETA()
{
    QMenu contextMenu(this);

    QAction action1("Remettre la valeur de Thêta à zéro", this);
    QAction action2("Réinitialiser Thêta", this);

    connect(&action1, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Thêta", "Remettre la valeur de Thêta à  zéro ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            angle.THETA = 0;
            updateAngles();
        }
    });
    connect(&action2, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Phi", "Réinitialiser Thêta ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            ard->deplace("50", "T");
            ard->deplace("-24.2", "T"); }
            angle.THETA = 0;
            updateAngles();
    });

    contextMenu.addAction(&action1);
    contextMenu.addAction(&action2);

    contextMenu.exec(QCursor::pos());
}

void MainWindow::ShowContextMenuPSI()
{
    QMenu contextMenu(this);

    QAction action1("Remettre la valeur de Psi à zéro", this);

    connect(&action1, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Thêta", "Remettre la valeur de Psi à  zéro ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            angle.PSI = 0;
            updateAngles();
        }
    });

    contextMenu.addAction(&action1);

    contextMenu.exec(QCursor::pos());
}

void MainWindow::ShowContextMenuZ()
{
    QMenu contextMenu(this);

    QAction action1("Remettre la valeur de Z à zéro", this);
    QAction action2("Réinitialiser Z", this);

    connect(&action1, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Thêta", "Remettre la valeur de Z à  zéro ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            angle.Z = 0;
            updateAngles();
        }
    });
    connect(&action2, &QAction::triggered, [this]() {
        if(QMessageBox::question(this, "Phi", "Réinitialiser Z ?",
                                 QMessageBox::Yes|QMessageBox::Cancel) == 0x00004000) {
            ard->deplace("-30", "Z");
            ard->deplace("1", "Z"); }
            angle.Z = 0;
            updateAngles();
    });

    contextMenu.addAction(&action1);
    contextMenu.addAction(&action2);

    contextMenu.exec(QCursor::pos());
}

void MainWindow::on_boutonReglages_clicked()
{
    QTranslator qtTranslator;

    parametres p(this);

    if(p.exec())
    {
        g.langue = p.langue();
        if(g.langue=="EN") english();
        else francais();
    }
}

void MainWindow::english()
{
    ui->boutonSpectre->setText("Spectrum");
    ui->boutonImage->setText("Camera");
    ui->boutonCanalisation->setText("Channeling");
    ui->boutonReglages->setText("Settings");
    ui->boutonLumiere->setText("Light");
    ui->boutonZero->setText("Zero");
    ui->boutonDemarrer->setText("Start");
    ui->labelCourriel->setText("email");
    ui->tableEchantillons->setHorizontalHeaderLabels(
                QStringList({"Sample", "radius", "psi(°)", "phi(°)", "Integration", "type", "Rotation", "folder"}));
}

void MainWindow::francais()
{
    ui->boutonSpectre->setText("Spectre");
    ui->boutonImage->setText("Caméra");
    ui->boutonCanalisation->setText("Canalisation");
    ui->boutonReglages->setText("Réglages");
    ui->boutonLumiere->setText("Lumière");
    ui->boutonZero->setText("Zéro");
    ui->boutonDemarrer->setText("Démarrer");
    ui->labelCourriel->setText("Courriel");
    ui->tableEchantillons->setHorizontalHeaderLabels(
                QStringList({"Échantillon", "rayon", "psi(°)", "phi(°)", "Intégration", "type",
                             "Rotation", "Répertoire"}));
}

void MainWindow::on_editCourriel_editingFinished()
{
    listeAdresses->valideCourriel(ui->editCourriel->text());
}

void MainWindow::changeNomSiFichierExiste(QFileInfo *fichierTemp, int i)
{
    QMessageBox question;
    QPushButton *changerNomFichier = question.addButton(tr("Changer de nom"), QMessageBox::ActionRole);
    question.setDefaultButton(changerNomFichier);
    question.addButton("Oui", QMessageBox::YesRole);
    bool ok;
    int j = 0;

    if(fichierTemp->exists())
    {
        question.setWindowTitle("Échantillon #"+QString::number(i+1));
        question.setText("Le fichier <b>"+QDir::toNativeSeparators(fichierTemp->absoluteFilePath())
                         +"</b> existe.\n\nÉcraser le fichier ?");
        question.exec();
        if(question.clickedButton() == changerNomFichier)
        {
            fichierTemp->setFile(QInputDialog::getText(this, "Échantillon #"+QString::number(i+1),
                                                     tr("Nouveau nom de fichier :"), QLineEdit::Normal,
                                                     fichierTemp->fileName(), &ok));

            if(!fichierTemp->absoluteFilePath().endsWith(".dat"))
                fichierTemp->setFile(fichierTemp->absoluteFilePath()+".dat");

            ui->tableEchantillons->item(i,j)->setText(fichierTemp->fileName());
        }
    }
}

void MainWindow::bougerGoniometre(double phi, double psi, double z)
{
    QString stringDepl;

    if(abs(phi-angle.PHI/100.0)>0.01) ard->deplace(toString(phi-angle.PHI/100.0, 2), "C");

    if(z>0.01)
    {
        if((psi+angle.PSI/100.0)>0.0)
            stringDepl = toString(180.0-(psi+angle.PSI/100.0), 2);
        else stringDepl = toString(-180.0-(psi+angle.PSI/100.0), 2);
    }

    if(abs(stringDepl.toDouble())>0.01) ard->deplace(stringDepl, "P");

    if(skip!=0)
    {
        if(skip==1) g.stop = false;
        else g.stop = true;
        return;
    }

    stringDepl = toString(z-angle.Z/100.0, 2);
    if(abs(stringDepl.toDouble())>0.01) ard->deplace(stringDepl, "Z");
}

void MainWindow::onTableEchantillonsSectionClicked(QPoint point)
{
    int index = ui->tableEchantillons->verticalHeader()->logicalIndexAt(point);

    if(index+1>g.numpoint) return;

    ui->tableEchantillons->selectRow(index);

    QMenu *menu = new QMenu(this);

    auto a = menu->addAction("Déplacer à cette position");
    auto b = menu->addAction("Supprimer cet élément");
    auto c = menu->addAction("Mesurer cet échantillon");
    auto d = menu->addAction("Mesurer à partir de cet échantillon");

    QObject::connect(a, &QAction::triggered, this, [this, menu, index, a](){
        a->deleteLater();
        menu->deleteLater();
        double rayon = 0.0;
        double anglePSI = 0.0;
        double anglePHI = 0.0;
        rayon = mesures[index+1].pointsmesure.x();
        anglePSI = mesures[index+1].pointsmesure.y();
        anglePHI = mesures[index+1].phi;
        bougerGoniometre(anglePHI, anglePSI, rayon);
    });

    QObject::connect(b, &QAction::triggered, this, [this, menu, index, b](){
        b->deleteLater();
        menu->deleteLater();
        onTableEchantillonsSectionDoubleClicked(index);
    });

    QObject::connect(c, &QAction::triggered, this, [this, menu, index, c](){
        c->deleteLater();
        menu->deleteLater();
        mesurerListe(index, true);
    });

    QObject::connect(d, &QAction::triggered, this, [this, menu, index, d](){
        d->deleteLater();
        menu->deleteLater();
        mesurerListe(index);
    });

    menu->exec(QCursor::pos());
    menu->clear();
}
