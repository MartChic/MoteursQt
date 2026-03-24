#ifndef DIALOGROCKINGCONFIRMATION_H
#define DIALOGROCKINGCONFIRMATION_H

#include <QDialog>
#include "listecourriel.h"

namespace Ui {
class DialogRockingConfirmation;
}

class DialogRockingConfirmation : public QDialog
{
    Q_OBJECT

public:
    explicit DialogRockingConfirmation(QString repertoire, QWidget *parent = nullptr);
    ~DialogRockingConfirmation();
    void GetOptions(bool &, bool &, bool &ampPsiInt, QString &);

private slots:
    void on_boutonRepertoire_clicked();
    void on_buttonBox_accepted();
    void on_checkBoxPsi_stateChanged(int arg1);
    void on_checkBoxPhi_stateChanged(int arg1);
    void on_checkBoxTheta_stateChanged(int arg1);

    void on_lineEditCourriel_editingFinished();

private:
    Ui::DialogRockingConfirmation *ui;
    bool amplitudePhi = true;
    bool amplitudeTheta = true;
    bool amplitudePsi = true;
    QString repertoire;
    listeCourriel listeAdresses;
};

#endif // DIALOGROCKINGCONFIRMATION_H
