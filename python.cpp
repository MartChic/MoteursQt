#include <QStringList>
#include <QFile>
#include <QProcess>
#include <QApplication>
#include <QThread>
#include <QCursor>
#include "python.h"

void pythonMCB::MCBstop()
{
    QEventLoop loop;
    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    erreurPython = false;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    processPython.start("python.exe stop.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return;
    }
    loop.exec();
    processPython.start("python.exe stop.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return;
    }
    loop.exec();
    QApplication::restoreOverrideCursor();
}

void pythonMCB::erreur(QProcess::ProcessError error)
{
    erreurPython = true;
    qDebug() << error;
}

bool pythonMCB::MCBstart()
{
    QEventLoop loop;

    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    erreurPython = false;
    QApplication::setOverrideCursor(Qt::WaitCursor);

    processPython.start("python.exe start.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return false;
    }

    loop.exec();

    QApplication::restoreOverrideCursor();

    return true;
}

void pythonMCB::MCBclear()
{
    QEventLoop loop;

    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    erreurPython = false;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    processPython.start("python.exe clear.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return;
    }

    loop.exec();

    QApplication::restoreOverrideCursor();
}

QStringList pythonMCB::MCBstat()
{
    QEventLoop loop;

    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    connect(&processPython, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(erreur(QProcess::ProcessError)));
    erreurPython = false;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    processPython.start("python.exe stat.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return QStringList("-1");
    }

    loop.exec();

    QStringList stat = QString(processPython.readAllStandardOutput()).split("\r\n", QString::SkipEmptyParts);
    QApplication::restoreOverrideCursor();

    if(stat.count()<2 || stat.at(0).toInt()==0) {
        stat.clear();
        stat.append("-1");
    }

    return stat;
}

void pythonMCB::MCBspec()
{
    QEventLoop loop;

    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    erreurPython = false;
    processPython.start("python.exe", QStringList() << "spec2.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return;
    }

    loop.exec();
}

QStringList pythonMCB::MCBreadSpec(double *spectreADC = nullptr)
{
    QEventLoop loop;

    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    erreurPython = false;
    connect(&processPython, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(erreur(QProcess::ProcessError)));
    processPython.start("python.exe", QStringList() << "spec2.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return QStringList("-1");
    }
    loop.exec();

    QByteArray ADC = "";
    QByteArray adcOutput = "";
    QByteArray line = "";
    QString ligne = "";
    QStringList listeIndex;
    QStringList stat = {"-1", "0"};

    listeIndex = QString(processPython.readAllStandardOutput()).split("\r\n");

    if(listeIndex.size()<1026)
    {
        qDebug() << "Spectre incomplet spec2.py";
        qDebug() << processPython.readAllStandardOutput();
        stat.clear();
        stat.append("-1");
        return stat;
    }

    for (int i = 0; i < listeIndex.size()-2; ++i) {
        spectreADC[i] = listeIndex.at(i).toDouble();
    }

    stat.replace(0, listeIndex.at(1024));
    stat.replace(1, listeIndex.at(1025));

    // spec2.py retourne live time et real time à la fin

    return stat;
}

QStringList pythonMCB::MCBreadSpecB(double *spectreADC = nullptr)
{
    QEventLoop loop;

    connect(&processPython, SIGNAL(finished(int, QProcess::ExitStatus)), &loop, SLOT(quit()));
    erreurPython = false;
    QByteArray ADC = "";
    QByteArray adcOutput = "";
    QByteArray line = "";
    QString ligne = "";
    QStringList listeIndex;
    QStringList stat = {"-1", "0"};

    connect(&processPython, SIGNAL(errorOccurred(QProcess::ProcessError)), this, SLOT(erreur(QProcess::ProcessError)));
    processPython.start("python.exe", QStringList() << "spec2.py");
    if(!processPython.waitForStarted(1000))
    {
        QApplication::restoreOverrideCursor();
        return QStringList("-1");
    }

    loop.exec();

    listeIndex = QString(processPython.readAllStandardOutput()).split("\r\n");

    if(listeIndex.size()<1026)
    {
        qDebug() << "Spectre incomplet spec2.py";
        qDebug() << processPython.readAllStandardOutput();
        stat.clear();
        stat.append("-1");
        return stat;
    }

    for (int i = 0; i < listeIndex.size()-2; ++i) {
        spectreADC[i] = listeIndex.at(i).toDouble();
    }

    stat.replace(0, listeIndex.at(1024));
    stat.replace(1, listeIndex.at(1025));

    // spec2.py retourne live time et real time à la fin

    return stat;
}
