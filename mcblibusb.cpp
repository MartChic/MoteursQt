#include "mcblibusb.h"
#include <QDebug>
#include <QThread>
#include <QtMath>
#include "libusb.h"

MCBlibusb::MCBlibusb()
{
}

MCBlibusb::~MCBlibusb()
{
}

void MCBlibusb::init()
{
    libusb_context *ctx = NULL;
    libusb_device **list;
    size_t count, i;

    int r = libusb_init(&ctx);
    if(r<0) qDebug() << "Impossible d'initialiser libusb";

    count = libusb_get_device_list(ctx, &list);

    for(i = 0; i < count; i++)
    {
        struct libusb_device_descriptor desc;

        libusb_get_device_descriptor(list[i], &desc);

        if(desc.idVendor == 0x0a2d && desc.idProduct == 0x0016)
        {
            dev_handle = libusb_open_device_with_vid_pid(ctx, 0x0a2d, 0x0016);
            qDebug() << "USB configuration (0=ok)" << libusb_set_configuration(dev_handle, 1);
            qDebug() << "USB claim_interface (0=ok)" << libusb_claim_interface(dev_handle, 0);
            qDebug() << "MCBUSB trouvé" << dev_handle;
            break;
        }
    }

    libusb_free_device_list(list, 1);
}

void MCBlibusb::release()
{
    libusb_release_interface(dev_handle, 0);
    qDebug() << "MCB release";
}

void MCBlibusb::start()
{
    unsigned char ret[4];
    int command_length = sizeof(start_command);

    if(dev_handle!=nullptr) erreur = libusb_bulk_transfer(dev_handle, 0x01, start_command, command_length, &nb_bytes, 5000);
    if(erreur!=0) qDebug() << "USBstart erreur" << libusb_error(erreur) << nb_bytes << "caractères écrits";

    libusb_bulk_transfer(dev_handle, 0x81, ret, 4, &nb_bytes, 1000);

    RBSactif = true;
}

void MCBlibusb::stop()
{
    unsigned char ret[4];
    int command_length = sizeof(stop_command);

    if(dev_handle!=nullptr) erreur = libusb_bulk_transfer(dev_handle, 0x01, stop_command, command_length, &nb_bytes, 5000);
    if(erreur!=0) qDebug() << "MCBstop erreur" << libusb_error(erreur) << nb_bytes << "caractères écrits";

    libusb_bulk_transfer(dev_handle, 0x81, ret, 4, &nb_bytes, 1000);

    RBSactif = false;
}

void MCBlibusb::clear()
{
    unsigned char ret[4];
    int command_length = sizeof(clear_command);

    if(dev_handle!=nullptr) erreur = libusb_bulk_transfer(dev_handle, 0x01, clear_command, command_length, &nb_bytes, 5000);
    if(erreur!=0) qDebug() << "MCBclear erreur" << libusb_error(erreur) << nb_bytes << "caractères écrits";

    libusb_bulk_transfer(dev_handle, 0x81, ret, 4, &nb_bytes, 1000);
}

QStringList MCBlibusb::spec(long (&spectreADC)[1024])
{
    if(dev_handle==nullptr) return {nullptr};

    stat.clear();
    sortie = nullptr;

    if(dev_handle!=nullptr) erreur = libusb_bulk_transfer(dev_handle, 0x01, stat_command, stat_length, &nb_bytes, 1000);
    if(erreur!=0) qDebug() << "stat write: " << libusb_error(erreur) << nb_bytes;

    if(dev_handle!=nullptr) erreur = libusb_bulk_transfer(dev_handle, 0x81, retStat, 40, &nb_bytes, 1000);
    if(erreur!=0) qDebug() << "stat read:" << libusb_error_name(erreur) << nb_bytes;

    for(i=0; i<nb_bytes; i++) sortie += qint32(retStat[i]);

    livetime = sortie.mid(4,10).toInt()*0.02;
    realtime = sortie.mid(14,10).toInt()*0.02;

    erreur = libusb_bulk_transfer(dev_handle, 0x01, spec_command, spec_length, &nb_bytes, 5000);
    if(erreur!=0) qDebug() << "Erreur commande spec" << libusb_error(erreur);

    if(dev_handle!=nullptr) erreur = libusb_bulk_transfer(dev_handle, 0x81, retSpec, 4096, &nb_bytes, 1000);

    for(i=0; i<1024; i++)
    {
        valeur = qint64(retSpec[i*4])+(qint64(retSpec[i*4+1])+(qint64(retSpec[i*4+2])+(qint64(retSpec[i*4+3])%0xC0)*256l)*256l)*256l;
        // if(valeur>=qPow(2.0,31.0)) valeur -= qPow(2.0,31.0);  //corrige un problème de l'ADC ERD
        spectreADC[i] = static_cast<long>(valeur);
    }

    stat.append(QString::number(livetime));
    stat.append(QString::number(realtime));

    return stat;
}
