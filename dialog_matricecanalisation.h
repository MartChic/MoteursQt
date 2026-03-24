#ifndef DIALOG_MATRICECANALISATION_H
#define DIALOG_MATRICECANALISATION_H

#include <QDialog>
#include <QDialogButtonBox>

namespace Ui {
class Dialog_matriceCanalisation;
}

class Dialog_matriceCanalisation : public QDialog
{
    Q_OBJECT

public:
    explicit Dialog_matriceCanalisation(QWidget *parent = nullptr);
    ~Dialog_matriceCanalisation();

private slots:
    void on_buttonBox_clicked(QAbstractButton *button);
    void on_boutonAppliquer_clicked();
    bool verifieBornes();

private:
    Ui::Dialog_matriceCanalisation *ui;
};

#endif // DIALOG_MATRICECANALISATION_H
