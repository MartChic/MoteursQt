#ifndef DIALOG_IMAGE_H
#define DIALOG_IMAGE_H

#include <QApplication>
#include <QWidget>
#include <QCamera>
#include <QVideoSink>
#include <QMediaCaptureSession>
#include <QVideoFrame>
#include <QDialog>
#include "imagewidget.h"

class dialog_image : public QDialog
{
    Q_OBJECT

public:
    explicit dialog_image(QWidget *parent = nullptr);
    void start();
    ~dialog_image();

private slots:
    void closeEvent(QCloseEvent *event);
    void processFrame(const QVideoFrame &frame);

private:
    QCamera* camera;
    QVideoSink *videoSink;
    QMediaCaptureSession *captureSession;
    ImageWidget *imageWidget;

signals:
    void anglesImageChanges();
    void valueChanged();
    void listeChangee();
    void updateImage();
    void deplacementDemande(QString deplace, QString moteur);
    void dialogImageFerme();
};

#endif // DIALOG_IMAGE_H
