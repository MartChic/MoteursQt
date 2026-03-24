#include <QMessageBox>
#include <QCloseEvent>
#include "barreprogres.h"
#include "arduino.h"

extern arduino *ard;

barreProgres::barreProgres(QWidget *parent) : QProgressDialog(parent)
{
    disconnect(this, SIGNAL(canceled()), this, SLOT(cancel()));
    connect(this, SIGNAL(canceled()), this, SLOT(progresCancel()));
}

void barreProgres::closeEvent(QCloseEvent *event)
{
    QMessageBox::StandardButton msg;

    msg = QMessageBox::question(this, "Canalisation",
                                "Interrompre le balayage ?",
                                QMessageBox::Yes|QMessageBox::No, QMessageBox::No);

    if(msg == QMessageBox::Yes)
    {
        event->accept();
        cancel();
    }
    else event->ignore();
}

void barreProgres::progresCancel()
{
    QMessageBox::StandardButton msg;

    msg = QMessageBox::question(this, "Canalisation",
                                "Interrompre le balayage ?",
                                QMessageBox::Yes|QMessageBox::No, QMessageBox::No);

    if(msg == QMessageBox::Yes)
    {
        ard->stop();
        cancel();
    }
    else return;
}
