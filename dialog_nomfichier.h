#ifndef DIALOG_NOMFICHIER_H
#define DIALOG_NOMFICHIER_H

#include <QDialog>
#include <QDoubleValidator>

namespace Ui {
class Dialog_nomFichier;
}

class Dialog_nomFichier : public QDialog
{
    Q_OBJECT

public:
    explicit Dialog_nomFichier(QWidget *parent = nullptr);

private slots:
    void on_boutonRepertoire_clicked();
    void on_buttonBox_accepted();

private:
    Ui::Dialog_nomFichier *ui;
//    QDoubleValidator *valCharge;
//    QDoubleValidator *valPhi;
//    QDoubleValidator *valAngle;
//    QDoubleValidator *valRayon;
};

#endif // DIALOG_NOMFICHIER_H
