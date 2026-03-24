#include "dialog_marges.h"
#include "ui_dialog_marges.h"
#include "globales.h"
#include <QIntValidator>
#include <QCloseEvent>
#include <QPushButton>
#include <QMessageBox>

dialog_marges::dialog_marges(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::dialog_marges)
{
    ui->setupUi(this);

    ui->editXMin->setValidator(new QIntValidator(-1000,2000));
    ui->editXMax->setValidator(new QIntValidator(1,2000));
    ui->editYMin->setValidator(new QIntValidator(0,100000));
    ui->editYMax->setValidator(new QIntValidator(1,100000));

    ui->editXMin->setText(QString::number(g.xmin));
    ui->editXMax->setText(QString::number(g.xmax));
    ui->editYMin->setText(QString::number(g.ymin));
    ui->editYMax->setText(QString::number(g.ymax));

    ui->editXMin->setFocus();
}

dialog_marges::~dialog_marges()
{
    delete ui;
}

void dialog_marges::on_buttonBox_clicked(QAbstractButton *button)
{
    if(button!=ui->buttonBox->button(QDialogButtonBox::Ok))
    {
        emit rejected();
        return;
    }

    if((ui->editXMin->text().toDouble()<ui->editXMax->text().toDouble()) &&
            (ui->editYMin->text().toDouble()<ui->editYMax->text().toDouble()))
    {
        g.xmin = ui->editXMin->text().toDouble();
        g.xmax = ui->editXMax->text().toDouble();
        g.ymin = ui->editYMin->text().toDouble();
        g.ymax = ui->editYMax->text().toDouble();

        emit accepted();
    }
    else
    {
        QMessageBox msgBox;
        msgBox.setText("Le max doit être plus élevé que le min !");
        msgBox.exec();

        emit rejected();
    }
}
