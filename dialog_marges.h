#ifndef DIALOG_MARGES_H
#define DIALOG_MARGES_H

#include <QDialog>
#include <QDialogButtonBox>

namespace Ui {
class dialog_marges;
}

class dialog_marges : public QDialog
{
    Q_OBJECT

public:
    explicit dialog_marges(QWidget *parent = nullptr);
    ~dialog_marges();

private slots:
    void on_buttonBox_clicked(QAbstractButton *button);

private:
    Ui::dialog_marges *ui;
};

#endif // DIALOG_MARGES_H
