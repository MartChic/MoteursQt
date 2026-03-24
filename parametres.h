#ifndef PARAMETRES_H
#define PARAMETRES_H

#include <QObject>
#include <QDialog>
#include <QGroupBox>

class parametres : public QDialog
{
    Q_OBJECT
public:
    explicit parametres(QWidget *parent = nullptr);
    QString langue();

private:
    QGroupBox *creerGroupe();
    QString langueChoisie;

signals:

public slots:
};

#endif // PARAMETRES_H
