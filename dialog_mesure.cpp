#include "dialog_mesure.h"
#include <QMessageBox>
#include <QInputDialog>
#include "globales.h"

dialog_mesure::dialog_mesure(QWidget *parent) : QDialog(parent)
{
    QString labelBoutonRepertoire = "Répertoire";
    QString labelNomFichier = "Nom de fichier";
    QString labelCourriel = "Courriel";
    QString labelRotation = "Rotation continue";
    QString labelListMode = "Mode liste";

    if(g.langue=="EN")
    {
        labelBoutonRepertoire = "Folder";
        labelNomFichier = "Filename";
        labelCourriel = "Email";
        labelRotation = "Continuous Rotation";
        labelListMode = "List mode";
    }

    g.rotationContinue = false;

    l = new QGridLayout;
    boutonRepertoire = new QPushButton(labelBoutonRepertoire);
    boutonCharge = new QComboBox(this);
    boutonCharge->addItem("µC");
    boutonCharge->addItem("minutes");
    editRepertoire = new QLineEdit("");
    editNomFichier = new QLineEdit("");
    editCharge = new QLineEdit(QString::number(g.charge));
    editCourriel = new QLineEdit(g.courriel);
    boiteRotation = new QCheckBox;
    boiteRotation = new QCheckBox;
    boiteCourant = new QCheckBox;
    OK = new QDialogButtonBox(QDialogButtonBox::Ok);
    CANCEL = new QDialogButtonBox(QDialogButtonBox::Cancel);

    // "list mode"
    boiteListMode = new QCheckBox;
    editListMode = new QLineEdit("");
    editListMode->setMaximumWidth(50);

    int rangee = 0;
    l->addWidget(boutonRepertoire,rangee,0);
    l->addWidget(editRepertoire,rangee,1);
    l->addWidget(new QLabel(labelNomFichier),++rangee,0,Qt::AlignRight);
    l->addWidget(editNomFichier,rangee,1);
    l->addWidget(boutonCharge,++rangee,0,Qt::AlignRight);
    l->addWidget(editCharge,rangee,1);
    l->addWidget(new QLabel(labelCourriel),++rangee,0,Qt::AlignRight);
    l->addWidget(editCourriel,rangee,1);
    l->addWidget(new QLabel(labelRotation),++rangee,0,Qt::AlignRight);
    l->addWidget(boiteRotation,rangee,1);
    l->addWidget(new QLabel(labelListMode),++rangee,0,Qt::AlignRight);
    l->addWidget(boiteListMode,rangee,1);
    QHBoxLayout *layoutListMode = new QHBoxLayout;
    l->addWidget(new QLabel("Fichier créé chaque"),++rangee,0,Qt::AlignRight);
    layoutListMode->addWidget(editListMode);
    layoutListMode->addWidget(new QLabel("secondes"));
    l->addLayout(layoutListMode,rangee,1);
    l->addWidget(new QLabel("Fichier courant"),++rangee,0,Qt::AlignRight);
    l->addWidget(boiteCourant,rangee,1);
    l->addWidget(OK,++rangee,0);
    l->addWidget(CANCEL,rangee,1,Qt::AlignLeft);
    l->setColumnMinimumWidth(1,250);

    connect(OK, SIGNAL(accepted()), this, SLOT(accept()));
    connect(CANCEL, SIGNAL(rejected()), this, SLOT(reject()));
    connect(boutonRepertoire, &QPushButton::clicked, [this]() {
        g.dernierRepertoire = QFileDialog::getExistingDirectory(nullptr, "", g.dernierRepertoire);
        editRepertoire->setText(QDir::toNativeSeparators(g.dernierRepertoire));
    });
    connect(editCourriel, SIGNAL(editingFinished()), this, SLOT(verifieCourriel()));

    connect(editRepertoire, &QLineEdit::textChanged, [this]() {
        QStringList listeNomFichiers;
        QFileInfoList listeFichiers = QDir(QDir::fromNativeSeparators(editRepertoire->text())).entryInfoList(QStringList(QStringList() << "*.dat"), QDir::Files);
        for (int i = 0; i < listeFichiers.size(); i++) listeNomFichiers.append(listeFichiers.at(i).fileName());
        QCompleter *fichiersCompleter = new QCompleter(listeNomFichiers);
        fichiersCompleter->setCaseSensitivity(Qt::CaseInsensitive);
        editNomFichier->setCompleter(fichiersCompleter);
//        editNomFichier->setFocus();
     } );

    listeAdresses = new listeCourriel;
    editRepertoire->setText(QDir::toNativeSeparators(g.dernierRepertoire));
    editCourriel->setCompleter(listeAdresses->fileEditCompleter);
    if(g.type=='I') boutonCharge->setCurrentIndex(0);
    else boutonCharge->setCurrentIndex(1);

    setLayout(l);
    setWindowTitle("Mesure");
    setTabOrder(editRepertoire, editNomFichier);
    setTabOrder(editNomFichier, boutonCharge);
    setTabOrder(boutonCharge, editCharge);
    setTabOrder(editCharge, editCourriel);
    setTabOrder(editCourriel, OK);
    setTabOrder(OK, CANCEL);
}

void dialog_mesure::accept()
{
    bool estUnNombre = false;
    double charge;

    charge = editCharge->text().toDouble(&estUnNombre);

    if(estUnNombre && charge>0 && editNomFichier->text()!="")
    {
        if(boutonCharge->currentIndex()==0) g.type='I';
        else g.type = 'M';
        g.charge = editCharge->text().toDouble();
        g.nomFichier = editNomFichier->text();
        g.dernierRepertoire = QDir::fromNativeSeparators(editRepertoire->text());
        if(boiteRotation->isChecked()) g.rotationContinue = true;
        if(listeAdresses->valideCourriel(editCourriel->text()) && editCourriel->text()!="")
        {
            g.courriel = editCourriel->text();
        }
        g.tempsListMode = editListMode->text().toInt();
        g.listMode = boiteListMode->isChecked();
        g.fichierCourant = boiteCourant->isChecked();

        QDialog::accept();
    }
}

void dialog_mesure::verifieCourriel()
{
    listeAdresses->valideCourriel(editCourriel->text());
}
