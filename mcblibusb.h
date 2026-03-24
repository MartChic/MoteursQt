#ifndef MCBLIBUSB_OLD_H
#define MCBLIBUSB_OLD_H

#include "libusb.h"
#include <QObject>

class MCBlibusb
{
public:
    MCBlibusb();
    ~MCBlibusb();
    void start();
    void stop();
    void clear();
    QStringList spec(long (&spectreADC)[1024]);
    void init();
    void release();
    bool online = true;
    bool RBSactif;
    bool ERDactif;

private:
    libusb_device_handle *dev_handle = nullptr;
    struct usb_device *dev = nullptr;
    struct usb_bus *bus;
    int erreur = -1;
    qint64 valeur = 0;
    double realtime = 0;
    double livetime = 0;
    int nb_bytes = 0;
    int i;
    QByteArray sortie = nullptr;
    QStringList stat;
    int command_length;
    unsigned char retSpec[4096];
    unsigned char retStat[40];
    unsigned char start_command[11] = {0x0a, 0x05, 0x00, 0x08, 0x04, 0x02, 0x53, 0x54, 0x41, 0x52, 0x54};
    unsigned char stop_command[10] = {0x0a, 0x04, 0x00, 0x08, 0x04, 0x02, 0x53, 0x54, 0x4f, 0x50};
    unsigned char clear_command[11] = {0x0a, 0x05, 0x00, 0x08, 0x04, 0x02, 0x43, 0x4c, 0x45, 0x41, 0x52};
    unsigned char stat_command[15] = {0x0a, 0x09, 0x00, 0x08, 0x04, 0x02, 0x53, 0x48, 0x4f, 0x57, 0x5f, 0x53, 0x54, 0x41, 0x54};
    unsigned char spec_command[7] = {0x03, 0x00, 0x10, 0x00, 0x00, 0x00, 0xd3};
    int stat_length = sizeof(stat_command);
    int spec_length = sizeof(spec_command);

// private slots:
//     void switchMCB();
};

#endif // MCBLIBUSB_OLD_H
