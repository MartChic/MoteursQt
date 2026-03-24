#include "questioncharge.h"
#include "ui_questioncharge.h"
#include "globales.h"

questionCharge::questionCharge(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::questionCharge)
{
    ui->setupUi(this);
}

questionCharge::~questionCharge()
{
    delete ui;
}

void questionCharge::accept()
{
    bool estUnNombre = false;
    double charge;

    charge = ui->editCharge->text().toDouble(&estUnNombre);

    if(estUnNombre && charge>0)
    {
        g.charge = charge;
        QDialog::accept();
    }   
}
