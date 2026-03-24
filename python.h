#ifndef PYTHON_H
#define PYTHON_H

#include <QProcess>
#include <QDebug>
#include "globales.h"

class pythonMCB : public QObject
{
    Q_OBJECT

private:
    bool erreurPython = false;
    QProcess processPython;

public:
    pythonMCB() {
        processPython.setWorkingDirectory("c:/MoteursQt/python");
    }
    virtual ~pythonMCB() {}
    void MCBclear();
    bool MCBstart();
    void MCBstop();
    void MCBspec();
    QStringList MCBstat();
    QStringList MCBreadSpec(double *spectreADC);
    QStringList MCBreadSpecB(double *spectreADC);

public slots:
    void erreur(QProcess::ProcessError error);
};

#endif // PYTHON_H
