#include "parametres.h"
#include <QLayout>
#include <QDialogButtonBox>
#include <QRadioButton>
#include <QPushButton>
#include "globales.h"

parametres::parametres(QWidget *parent) : QDialog(parent)
{
    QVBoxLayout *l = new QVBoxLayout;
    QHBoxLayout *lh = new QHBoxLayout;

    QDialogButtonBox *OK = new QDialogButtonBox(QDialogButtonBox::Ok);
    QDialogButtonBox *CANCEL = new QDialogButtonBox(QDialogButtonBox::Cancel);
    QPushButton *boutonSwitchUSB = new QPushButton("Permuter les MCB");

    connect(OK, SIGNAL(accepted()), this, SLOT(accept()));
    connect(CANCEL, SIGNAL(rejected()), this, SLOT(reject()));
    connect(boutonSwitchUSB, SIGNAL(clicked()), this, SLOT(switchUSB()));

    l->addWidget(creerGroupe());
    l->addWidget(boutonSwitchUSB);

    if(g.langue=="FR")
    {
        setWindowTitle("Paramètres");
        langueChoisie = "FR";
    }
    else
    {
        setWindowTitle("Parameters");
        langueChoisie = "EN";
    }

    l->addStretch(1);
    lh->addWidget(OK);
    lh->addWidget(CANCEL);
    l->addLayout(lh);
    setLayout(l);

    setFixedWidth(200);
}


QGroupBox *parametres::creerGroupe()
{
    QGroupBox *groupBox = new QGroupBox(tr("Langue"));

    QRadioButton *boutonFrancais = new QRadioButton("Français");
    QRadioButton *boutonAnglais = new QRadioButton("English");

    if(g.langue=="FR") boutonFrancais->setChecked(true);
    else boutonAnglais->setChecked(true);

    connect(boutonAnglais, &QRadioButton::clicked, [this]() {
        langueChoisie = "EN";
    });
    connect(boutonFrancais, &QRadioButton::clicked, [this]() {
        langueChoisie = "FR";
    });

    QVBoxLayout *vbox = new QVBoxLayout;
    vbox->addWidget(boutonFrancais);
    vbox->addWidget(boutonAnglais);
    vbox->addStretch(1);
    groupBox->setLayout(vbox);

    return groupBox;
}

QString parametres::langue()
{
    return langueChoisie;
}
