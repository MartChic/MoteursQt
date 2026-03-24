#ifndef IMAGEWIDGET_H
#define IMAGEWIDGET_H

#include "qevent.h"
#include <QWidget>
#include <QImage>

class ImageWidget : public QWidget {
    Q_OBJECT

public:
    explicit ImageWidget(QWidget *parent = nullptr);
    void setImage(const QImage &image);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QImage currentImage;
    QPixmap createCirclePixmap(int size, const QColor &color);
    void setCursorSize(int cursorSize, QColor color);
    bool switchCursor = false;
    // int diametre = 200;

signals:
    void listeChangeeCamera();
};

#endif // IMAGEWIDGET_H
