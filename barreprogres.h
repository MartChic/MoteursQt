#ifndef BARREPROGRES_H
#define BARREPROGRES_H

#include <QObject>
#include <QWidget>
#include <QProgressDialog>

class barreProgres : public QProgressDialog
{
    Q_OBJECT

public:
    explicit barreProgres(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void progresCancel();
};

#endif // BARREPROGRES_H
