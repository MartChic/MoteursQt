#include "globales.h"
#include <QRegularExpression>

globales::globales()
{

}

QString toString(double num, int precision)
{
    QString str = QString::number(num, 'f', precision);

    str.remove(QRegularExpression("0+$")); // Remove any number of trailing 0's
    str.remove(QRegularExpression("\\.$")); // If the last character is just a '.' then remove it

    return str;
}
