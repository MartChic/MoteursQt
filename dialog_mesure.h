#ifndef DIALOG_MESURE_H
#define DIALOG_MESURE_H

#include <QObject>
#include <QWidget>
#include <QLayout>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QLabel>
#include <QFileDialog>
#include <QCompleter>
#include <QDialog>
#include "listecourriel.h"

class dialog_mesure : public QDialog
{
    Q_OBJECT
public:
    explicit dialog_mesure(QWidget *parent = nullptr);
    QLineEdit *editCourriel;

private:
    QGridLayout *l;
    QPushButton *boutonRepertoire;
    QComboBox *boutonCharge;
    QLineEdit *editRepertoire;
    QLineEdit *editNomFichier;
    QLineEdit *editCharge;
    QCheckBox *boiteRotation;
    QCheckBox *boiteListMode;
    QLineEdit *editListMode;
    QCheckBox *boiteCourant;
    QDialogButtonBox *OK;
    QDialogButtonBox *CANCEL;
    listeCourriel *listeAdresses;

private slots:
    void accept() override;
    void verifieCourriel();
};

#endif // DIALOG_MESURE_H
