#include "dialog_matricecanalisation.h"
#include "globales.h"
#include <QMessageBox>
#include "ui_dialog_matricecanalisation.h"
#include <QPushButton>

Dialog_matriceCanalisation::Dialog_matriceCanalisation(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::Dialog_matriceCanalisation)
{
    ui->setupUi(this);
    ui->editCanalMin->setText(QString::number(g.min));
    ui->editCanalMax->setText(QString::number(g.max));
}

Dialog_matriceCanalisation::~Dialog_matriceCanalisation()
{
    delete ui;
}

void Dialog_matriceCanalisation::on_buttonBox_clicked(QAbstractButton *button)
{
    if(button!=ui->buttonBox->button(QDialogButtonBox::Ok))
    {
        emit rejected();
        return;
    }

    if(verifieBornes()) emit accepted();
    else emit rejected();
}

void Dialog_matriceCanalisation::on_boutonAppliquer_clicked()
{
    verifieBornes();
}

bool Dialog_matriceCanalisation::verifieBornes()
{
    if((ui->editCanalMin->text().toDouble()<ui->editCanalMax->text().toDouble()))
    {
        g.canalMin = ui->editCanalMin->text().toInt();
        g.canalMax = ui->editCanalMax->text().toInt();

        return true;
    }
    else
    {
        QMessageBox msgBox;
        msgBox.setText("Le max doit être plus élevé que le min !");
        msgBox.exec();

        return false;
    }
}
