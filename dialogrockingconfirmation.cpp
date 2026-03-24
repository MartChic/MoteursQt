#include "dialogrockingconfirmation.h"
#include "ui_dialogrockingconfirmation.h"
#include <QFileDialog>
#include "globales.h"

DialogRockingConfirmation::DialogRockingConfirmation(QString repertoire, QWidget *parent) :
    QDialog(parent),
    ui(new Ui::DialogRockingConfirmation)
{
    ui->setupUi(this);
    ui->lineEdit->setText(repertoire);
    ui->lineEditCourriel->setCompleter(listeAdresses.fileEditCompleter);
    ui->lineEditCourriel->setText(g.courriel);
    ui->editAmplitude->setText(QString::number(g.amplitude));
    ui->editPas->setText(QString::number(g.pas));
    ui->editMin->setText(QString::number(g.min));
    ui->editMax->setText(QString::number(g.max));
    ui->editFluence->setText(QString::number(g.fluence));
    ui->checkBoxPhi->setChecked(true);
    if(g.type=='I') ui->boutonCharge->setChecked(true);
    else ui->boutonTemps->setChecked(true);
}

DialogRockingConfirmation::~DialogRockingConfirmation()
{
    delete ui;
}

void DialogRockingConfirmation::on_boutonRepertoire_clicked()
{
    repertoire = QFileDialog::getExistingDirectory(this, tr("Choisir le répertoire"),
                                                    "c:/RBS/",
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);

    ui->lineEdit->setText(repertoire);
}

void DialogRockingConfirmation::on_buttonBox_accepted()
{
    if(!ui->checkBoxPhi->isChecked()) amplitudePhi = false;
    if(!ui->checkBoxTheta->isChecked()) amplitudeTheta = false;
    if(!ui->checkBoxPsi->isChecked()) amplitudePsi = false;

    repertoire = ui->lineEdit->text();
    g.amplitude = ui->editAmplitude->text().toDouble();
    g.pas = ui->editPas->text().toDouble();
    g.min = ui->editMin->text().toInt();
    g.max = ui->editMax->text().toInt();
    g.fluence = ui->editFluence->text().toDouble();
    if(ui->boutonCharge->isChecked()) g.type = 'I';
    else g.type = 'M';

    if(!QDir(repertoire).exists()) QDir().mkdir(repertoire.toLatin1());
}

void DialogRockingConfirmation::GetOptions(bool &ampPhiInt, bool &ampThetaInt, bool &ampPsiInt, QString &rep)
{
    ampPhiInt = amplitudePhi;
    ampThetaInt = amplitudeTheta;
    ampPsiInt = amplitudePsi;
    rep = repertoire;
}

void DialogRockingConfirmation::on_checkBoxPsi_stateChanged(int arg1)
{
    if(arg1)
    {
        ui->checkBoxPhi->setCheckState(Qt::Unchecked);
        ui->checkBoxTheta->setCheckState(Qt::Unchecked);
    }
}

void DialogRockingConfirmation::on_checkBoxPhi_stateChanged(int arg1)
{
    if(arg1) ui->checkBoxPsi->setCheckState(Qt::Unchecked);
}

void DialogRockingConfirmation::on_checkBoxTheta_stateChanged(int arg1)
{
    if(arg1) ui->checkBoxPsi->setCheckState(Qt::Unchecked);
}


void DialogRockingConfirmation::on_lineEditCourriel_editingFinished()
{
    QString adresseTemp = ui->lineEditCourriel->text();

    if(listeAdresses.valideCourriel(adresseTemp) && adresseTemp!="") g.courriel = ui->lineEditCourriel->text();

    if(listeAdresses.valideCourriel(adresseTemp) && !listeAdresses.listeAdresses.contains(adresseTemp))
    {
        listeAdresses.listeAdresses.append(adresseTemp);
        listeAdresses.ecrireAdresses();
    }
}
