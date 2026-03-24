#include "dialog_image.h"
#include <QCamera>
#include <QVideoWidget>
#include <QMediaDevices>
#include <QMediaCaptureSession>
#include <QMouseEvent>
#include <QMessageBox>
#include <QBoxLayout>
#include <QThread>
#include <QSerialPort>
#include <QPainter>
#include <QWidget>
#include <QtMath>
#include "arduino.h"
#include "globales.h"

//#define facteur 0.158  // conversion pixel -> mm
//#define facteur 0.152
#define PI 3.14159265

extern arduino *ard;

dialog_image::dialog_image(QWidget *parent) : QDialog(parent)
{
    // this->setFixedSize(810, 600);
    camera = new QCamera(this);
    videoSink = new QVideoSink(this);

    QGridLayout *layout = new QGridLayout;
    imageWidget = new ImageWidget(this);
    layout->addWidget(imageWidget);

    connect(imageWidget, &ImageWidget::listeChangeeCamera, this, &dialog_image::listeChangee);

    setLayout(layout);

    captureSession = new QMediaCaptureSession;
    captureSession->setCamera(camera);
    captureSession->setVideoSink(videoSink);

    connect(videoSink, &QVideoSink::videoFrameChanged, this, &dialog_image::processFrame);

    camera->start();
}

void dialog_image::processFrame(const QVideoFrame &frame) {
    if (!frame.isValid()) {
        return;
    }

    QVideoFrame cloneFrame = frame;
    cloneFrame.map(QVideoFrame::ReadOnly);

    QImage image = cloneFrame.toImage();

    QImage mutableImage = image.copy();
    QPainter painter(&mutableImage);

    int i;
    double r, alpha;

    QPen pen(Qt::yellow);

    painter.setRenderHint(QPainter::Antialiasing);

    pen.setWidth(2);
    painter.setPen(pen);

    painter.drawEllipse(QPointF(g.centreX, g.centreY-angle.Z/100.0/g.mmPixel), 2.0, 2.0);

    painter.drawLine(QPointF(g.centreX, g.centreY-angle.Z/100.0/g.mmPixel),
                     QPointF(g.centreX+50*sin(angle.PSI/100.0*PI/180.0),
                     g.centreY-angle.Z/100.0/g.mmPixel-50*cos(angle.PSI/100.0*PI/180.0)));

    painter.setPen(Qt::white);
    painter.drawLine(g.centreX, g.centreY-35, g.centreX, g.centreY+35);  // ligne verticale
    painter.drawLine(g.centreX-35, g.centreY, g.centreX+35, g.centreY);  // ligne horizontale

    painter.setBrush(Qt::white);

    for(i=1; i<=g.numpoint; i++)
    {
        r = mesures[i].pointsmesure.x();
        alpha = (mesures[i].pointsmesure.y()+angle.PSI/100.0)*PI/180.0;  // coordonnées dans le référentiel de l'image
        painter.setPen(Qt::white);
        painter.drawEllipse(QPointF(r*sin(alpha)/g.mmPixel+g.centreX,
                                    g.centreY-(angle.Z/100.0+r*cos(alpha))/g.mmPixel), 5, 5);
        painter.setPen(Qt::black);
        painter.drawText(QPointF(g.centreX-3+r*sin(alpha)/g.mmPixel,
                                 g.centreY+4-(angle.Z/100.0+r*cos(alpha))/g.mmPixel), QString::number(i));
    }


    imageWidget->setImage(mutableImage);

    cloneFrame.unmap();
}

dialog_image::~dialog_image()
{
    emit listeChangee();

    camera->stop();
}

void dialog_image::closeEvent(QCloseEvent *event)
{
    emit dialogImageFerme();
    camera->stop();
    event->accept();
}

void dialog_image::start()
{
    camera->start();
}
