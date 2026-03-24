#include <QMessageBox>
#include <QFile>
#include <QFileInfo>
#include <QPushButton>
#include <QFileDialog>
#include <QDir>
#include "confirmationnomfichier.h"

confirmationNomFichier::confirmationNomFichier(QObject *parent, QFile *fichier) : QObject(parent)
{
    QFileInfo nomFichier(QDir::toNativeSeparators(fichier->fileName()));

    if(fichier->exists())
    {
        QMessageBox question;
        QPushButton *changerNomFichier = question.addButton(tr("Changer de nom"), QMessageBox::ActionRole);
        question.setDefaultButton(changerNomFichier);
        question.addButton("Oui", QMessageBox::YesRole);
        QPushButton *annuler = question.addButton("Annuler", QMessageBox::RejectRole);
        question.setWindowTitle(nomFichier.fileName());
        question.setText("Le fichier <b>"+QDir::toNativeSeparators(fichier->fileName().replace("//", "/"))+"</b> existe.\n\nÉcraser le fichier&nbsp;?");
        question.exec();
        if (question.clickedButton() == changerNomFichier)
        {
            fichier = new QFile(QFileDialog::getSaveFileName(nullptr, tr("Nouveau nom de fichier :"), "",
                                                     tr("(*.dat)")));
        }
        if(question.clickedButton() == annuler) fichier->setFileName("");
    }
}
