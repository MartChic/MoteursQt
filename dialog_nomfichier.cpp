#include "dialog_nomfichier.h"
#include "ui_dialog_nomfichier.h"
#include "globales.h"
#include <QFileDialog>
#include <QDebug>
#include <QCompleter>
#include <QDir>

Dialog_nomFichier::Dialog_nomFichier(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dialog_nomFichier)
{
    ui->setupUi(this);

    if(g.langue=="EN")
    {
        ui->boutonRepertoire->setText("Folder");
        ui->labelNomFichier->setText("Filename");
        ui->labelRayon->setText("Radius");
        ui->checkRotationContinue->setText("Continuous Rotation");
    }

    if(g.numpoint>1)
    {
        ui->editNomfichier->setText(mesures[g.numpoint-1].nomFichier);
        ui->editCharge->setText(QString::number(mesures[g.numpoint-1].charge));
        ui->editPhi->setText(QString::number(mesures[g.numpoint-1].phi));
    }
    else ui->editPhi->setText(toString(angle.PHI/100.0, 2));

    connect(ui->editRepertoire, &QLineEdit::textChanged, [this]() {
        QStringList listeNomFichiers;
        QFileInfoList listeFichiers =
                QDir(QDir::fromNativeSeparators(ui->editRepertoire->text())).entryInfoList(QStringList(QStringList() << "*.dat"), QDir::Files);
        for (int i = 0; i < listeFichiers.size(); i++) listeNomFichiers.append(listeFichiers.at(i).fileName());
        QCompleter *fichiersCompleter = new QCompleter(listeNomFichiers);
        fichiersCompleter->setCaseSensitivity(Qt::CaseInsensitive);
        ui->editNomfichier->setCompleter(fichiersCompleter);
     } );

    ui->comboCharge->setCurrentIndex(g.typeIndex);
    ui->editRepertoire->setText(QDir::toNativeSeparators(g.dernierRepertoire));
    ui->editRayon->setText(QString::number(mesures[g.numpoint].pointsmesure.x(), 'f', 1));
    ui->editAngle->setText(QString::number(mesures[g.numpoint].pointsmesure.y()));
    ui->editNomfichier->setFocus();
}

void Dialog_nomFichier::on_boutonRepertoire_clicked()
{
    g.repertoirePoint = QFileDialog::getExistingDirectory(this, tr("Choisir le répertoire"),
                                                    "/home",
                                                    QFileDialog::ShowDirsOnly
                                                    | QFileDialog::DontResolveSymlinks);
    ui->editRepertoire->setText(QDir::toNativeSeparators(g.repertoirePoint));
}

void Dialog_nomFichier::on_buttonBox_accepted()
{
    QDir rep = QDir(ui->editRepertoire->text().toUtf8());

    mesures[g.numpoint].nomFichier = ui->editNomfichier->text().toUtf8();
    mesures[g.numpoint].charge = ui->editCharge->text().toDouble();
    mesures[g.numpoint].repertoire = ui->editRepertoire->text().toUtf8();
    mesures[g.numpoint].type = ui->comboCharge->currentIndex();
    mesures[g.numpoint].pointsmesure = QPointF(ui->editRayon->text().toDouble(), ui->editAngle->text().toDouble());
    mesures[g.numpoint].phi = ui->editPhi->text().toDouble();
    mesures[g.numpoint].rotationContinue = ui->checkRotationContinue->checkState();

    g.typeIndex = ui->comboCharge->currentIndex();
    g.repertoirePoint = mesures[g.numpoint].repertoire;
    g.dernierRepertoire = g.repertoirePoint;

    if(!rep.exists()) rep.root().mkdir(mesures[g.numpoint].repertoire);

    return;
}

