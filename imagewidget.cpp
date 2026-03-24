#include "imagewidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QDebug>
#include <QObject>
#include <QCursor>
#include <QInputDialog>
#include "dialog_nomfichier.h"
#include "arduino.h"
#include "globales.h"

#define PI 3.14159265

extern arduino *ard;

QPixmap ImageWidget::createCirclePixmap(int size, const QColor &color) {
    QPixmap pixmap(size, size);
    pixmap.fill(Qt::transparent); // Fill with transparency

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    QPen pen(Qt::black, 2, Qt::SolidLine);
    painter.setPen(pen); // No outline
    painter.setBrush(color);
    painter.drawEllipse(0, 0, size, size);
    painter.end();

    return pixmap;
}

ImageWidget::ImageWidget(QWidget *parent) : QWidget(parent) {
    setFixedSize(640,480);
    QWidget::setFocusPolicy(Qt::StrongFocus);
    setCursorSize(12, Qt::white);
}

void ImageWidget::setImage(const QImage &image) {
    currentImage = image;
    update(); // Redraw the widget with the new image
}

void ImageWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (!currentImage.isNull()) {
        QPainter painter(this);
        painter.drawImage(0, 0, currentImage);
    }
}

void ImageWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->modifiers() & Qt::AltModifier) {
        if (event->key() == Qt::Key_P) {
            if(switchCursor)
            {
                setCursorSize(g.rayonPetit, Qt::white);
                switchCursor = !switchCursor;
            }
            else
            {
                bool ok = true;
                g.rayonGros = QInputDialog::getInt(this, tr("Diamètre"),
                                                    tr(""), g.rayonGros, 0, 500, 1, &ok);
                if(ok) setCursorSize(g.rayonGros, Qt::transparent);
                switchCursor = !switchCursor;
            }
            event->accept(); // Accept the event to prevent further propagation
        }
    }
}

void ImageWidget::mousePressEvent(QMouseEvent *event) {
    QMessageBox question;
    question.addButton("Oui", QMessageBox::YesRole);
    question.addButton("Non", QMessageBox::NoRole);

    double x = 0.0;
    double y = 0.0;
    double r = 0.0;
    double anglePSI = 0.0;

    x = g.mmPixel*(event->position().x() - g.centreX);
    y = g.mmPixel*(g.centreY - event->position().y());
    r = round(sqrt(qPow(x,2.0)+qPow(y-angle.Z/100.0,2.0))*10.0)/10.0;
    anglePSI = round(-qAtan2(y-angle.Z/100.0,x)*180.0/PI*10.0)/10.0;

    if ((event->button() == Qt::LeftButton) && (event->modifiers() & Qt::ControlModifier)
         && (event->modifiers() & Qt::AltModifier))
    {
        question.setWindowTitle("Viseur");
        question.setText("Changer la position du viseur ?");
        if (question.exec() == 2) {
            g.centreX = event->position().x();
            g.centreY = event->position().y();
            if(switchCursor) g.mmPixel = 40.0/g.rayonGros;
        }
       return;
    }

    if ((event->button() == Qt::LeftButton) && (event->modifiers() == Qt::ShiftModifier))
    {
        if(g.langue=="EN") question.setWindowTitle("Move sample holder");
        else question.setWindowTitle("Déplacement");

        double deplacementZ = round((r-angle.Z/100.0)*10)/10;
        double alpha = round(atan2(x, (angle.Z/100.0-y))*180.0/PI*10.0)/10.0;

        QString tourne = "tourne=";
        if(g.langue=="EN") tourne = "Rotation: ";

        question.setText(tourne+QString::number(alpha, 'f', 1)+"° z="+QString::number(deplacementZ, 'f', 1));
        if(question.exec() == 2)
        {
            qDebug() << "deplacement "+QString::number(alpha)+", "+QString::number(alpha, 'f', 1);
            if(fabs(alpha) >= 0.01)
            {
                ard->deplace(QString::number(alpha, 'f', 1), "P");
            }
            ard->deplace(QString::number(deplacementZ, 'f', 1), "Z");
        }

        return;
    }

    if ((event->button() == Qt::LeftButton) && ((event->modifiers() == Qt::ControlModifier)))
    {
        g.numpoint++;

        if(anglePSI>90.0) anglePSI = anglePSI-270.0-angle.PSI/100.0;
        else anglePSI = 90.0+anglePSI-angle.PSI/100.0;
        if(anglePSI>180.0) anglePSI = anglePSI-360.0;
        if(anglePSI<-180.0) anglePSI = 360.0+anglePSI;
        // anglePSI = round(anglePSI);
        if(r<0.01) anglePSI = 0;

        mesures[g.numpoint].pointsmesure = QPointF(r, anglePSI);    // coordonnées dans le référentiel du porte-échantillon

        Dialog_nomFichier dlgNFich;
        dlgNFich.move(400,200);

        dlgNFich.setWindowTitle("Échantillon #"+QString::number(g.numpoint)+"  r="+QString::number(r, 'f', 1)
                          +" mm, angle="+QString::number(anglePSI)+"°");
        if(!dlgNFich.exec())
        {
            g.numpoint--;
            return;
        }

        emit listeChangeeCamera();
        QWidget::mousePressEvent(event);
        return;
    }

    // emit positionClic(event->pos());
    // Handle mouse press event
    QWidget::mousePressEvent(event);
}

void ImageWidget::setCursorSize(int cursorSize, QColor color)
{
    QPixmap circlePixmap = createCirclePixmap(cursorSize, color);

    // 2. Define the hotspot (center of the circle)
    int hotX = cursorSize / 2;
    int hotY = cursorSize / 2;

    // 3. Create the QCursor
    QCursor circleCursor(circlePixmap, hotX, hotY);

    // 4. Apply the cursor to the window
    setCursor(circleCursor);
}
