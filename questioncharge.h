#ifndef QUESTIONCHARGE_H
#define QUESTIONCHARGE_H

#include <QDialog>
#include <QAbstractButton>

namespace Ui {
class questionCharge;
}

class questionCharge : public QDialog
{
    Q_OBJECT

public:
    explicit questionCharge(QWidget *parent = nullptr);
    ~questionCharge();

private:
    Ui::questionCharge *ui;

private slots:
    void accept() override;
};

#endif // QUESTIONCHARGE_H
