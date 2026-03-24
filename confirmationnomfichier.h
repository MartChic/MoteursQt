#ifndef CONFIRMATIONNOMFICHIER_H
#define CONFIRMATIONNOMFICHIER_H

#include <QObject>
#include <QFile>

class confirmationNomFichier : public QObject
{
    Q_OBJECT
public:
    explicit confirmationNomFichier(QObject *parent = nullptr, QFile *fichier = nullptr);

signals:

public slots:
};

#endif // CONFIRMATIONNOMFICHIER_H
