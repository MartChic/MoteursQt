#include "fenetrespectre.h"
#include "confirmationnomfichier.h"
#include "smtp.h"
#include "arduino.h"
#include "dialog_mesure.h"
#include "mcblibusb.h"
#include "globales.h"

extern arduino *ard;
extern MCBlibusb *MCB;

mwChartView::mwChartView(QChart *chart) :
    QChartView(chart),
    m_isTouching(false)
{
    setRubberBand(QChartView::RectangleRubberBand);

    actionDezoom.setText("Dézoomer");
    actionEnregistrer.setText("Enregistrer le spectre");
    actionLog.setText("Log");
    actionEffacer.setText("Effacer");
    actionStart.setText("Start");
    actionStop.setText("Stop");
    actionLog.setCheckable(true);

    contextMenu.addAction(&actionDezoom);
    contextMenu.addAction(&actionEnregistrer);
    contextMenu.addAction(&actionLog);
    contextMenu.addAction(&actionStart);
    contextMenu.addAction(&actionStop);
    contextMenu.addAction(&actionEffacer);

    connect(&actionDezoom, &QAction::triggered, [this]() {
        emit unzoom(this->objectName());
        }
    );
    connect(&actionEnregistrer, &QAction::triggered, [this]() {
        emit fenetreEnregistrer();
        }
    );
    connect(&actionLog, &QAction::triggered, [this]() {
        emit toggleLog(this->objectName());
       }
    );
    connect(&actionStart, &QAction::triggered, [this]() {
        emit start();
        }
    );
    connect(&actionStop, &QAction::triggered, [this]() {
        emit stop();
        }
    );
    connect(&actionEffacer, &QAction::triggered, [this]() {
        emit efface(this->objectName());
        }
    );
}

fenetreSpectre::fenetreSpectre(QWidget *parent) : QDialog(parent)
{
    chartV = new mwChartView(spectreGraph);
    chartV->setMinimumHeight(280);
    chartV->setObjectName("RBS");
    g.nomFichier = "mesure";

    l = new QGridLayout();
    layoutGraphiques = new QVBoxLayout();
    QHBoxLayout *hlayout = new QHBoxLayout();

    boutonStart->setFixedWidth(65);
    boutonStop->setFixedWidth(65);
    boutonClear->setFixedWidth(65);
    boutonEnregistrer->setFixedWidth(65);
    boutonZoomVerticalAuto->setFixedWidth(23);
    boutonZoomVerticalAuto->setStyleSheet("QPushButton:checked { background-color: red; }");
    boutonZoomVerticalAuto->setCheckable(true);
    boutonZoomVerticalAuto->setToolTip("Zoom vertical automatique");
    boutonZoomVerticalAuto->setChecked(true);
    zoomActif = true;

    if(g.langue=="EN")
    {
        boutonStart->setText("Start");
        boutonClear->setText("Clear");
        boutonEnregistrer->setText("Save");
        boutonMesurer->setText("Acquire spectrum");
    }

    chartV->setCursor(Qt::CrossCursor);
    chartV->setChart(spectreGraph);
    hlayout->addWidget(boutonStart);
    hlayout->addWidget(boutonStop);
    hlayout->addWidget(boutonClear);
    hlayout->addWidget(boutonEnregistrer);
    hlayout->addWidget(boutonLog);
    hlayout->addWidget(boutonZoomVerticalAuto);
    hlayout->addWidget(boutonMesurer);
    hlayout->addSpacing(100);
    hlayout->addWidget(labelCourant);
    hlayout->addWidget(labelStat);
    hlayout->addSpacing(50);
    chartV->setRubberBand(QChartView::RectangleRubberBand);

    connect(boutonMesurer, SIGNAL(clicked()), this, SLOT(mesurer()));
    connect(boutonZoomVerticalAuto, SIGNAL(toggled(bool)), this, SLOT(zoomVerticalAuto(bool)));
    // connect(boutonStop, &QPushButton::clicked, [this]() {
    //     stop();
    //     }
    // );
    connect(chartV, SIGNAL(unzoom(QString)), this, SLOT(zoomReset(QString)));
    connect(chartV, SIGNAL(zoom()), this, SLOT(zoom()));
    connect(chartV, SIGNAL(positionSouris(const QPointF &, bool)), this, SLOT(positionSouris(const QPointF &, bool)));
    connect(chartV, SIGNAL(fenetreEnregistrer()), this, SLOT(enregistrerFichiers()));
    connect(chartV, SIGNAL(toggleLog(QString)), this, SLOT(axeLog(QString)));
    connect(chartV, SIGNAL(efface(QString)), this, SLOT(effacer(QString)));
    connect(chartV, SIGNAL(start()), this, SLOT(start()));
    connect(chartV, SIGNAL(stop()), this, SLOT(stop()));

    connect(timer, SIGNAL(timeout()), this, SLOT(lireSpectre()));

    l->addLayout(hlayout, 0, 0, Qt::AlignLeft);
    layoutGraphiques->addWidget(chartV);
    l->addLayout(layoutGraphiques, 1, 0);
    l->addWidget(labelPosX);

    axeX->setLabelFormat("%d");
    axeY->setLabelFormat("%d");
    axeLogY->setLabelFormat("%d");
    if(g.langue=="EN")
    {
        axeX->setTitleText("Channel");
        axeY->setTitleText("Counts");
        axeLogY->setTitleText("Counts");
    }
    else
    {
        axeX->setTitleText("Canal");
        axeY->setTitleText("Comptes");
        axeLogY->setTitleText("Comptes");
    }
    spectreGraph->legend()->setVisible(false);
    axeX->setRange(0, 1023);
    axeY->setRange(0, ymax);
    axeLogY->setRange(0, ymax);

    fsSerieSpectre->setUseOpenGL(true);

    spectreGraph->addAxis(axeX, Qt::AlignBottom);
    spectreGraph->addAxis(axeY, Qt::AlignLeft);
    spectreGraph->addSeries(fsSerieSpectre);
    fsSerieSpectre->attachAxis(axeX);
    fsSerieSpectre->attachAxis(axeY);
    for (int i=0; i<=1023; i++)
    {
        fsSerieSpectre->append(i,0.01);
    }

    setLayout(l);
    resize(640,400);
    setMinimumHeight(400);
    chartUpdate('0', "");
}

void fenetreSpectre::initialisation()
{
    connect(boutonStart, &QPushButton::clicked, [this]() {
        start();
    }
    );
    connect(boutonClear, &QPushButton::clicked, [this]() {
        effacer("RBS");
        }
    );
    connect(boutonEnregistrer, SIGNAL(clicked()), this, SLOT(enregistrer()));
}

void fenetreSpectre::chartUpdate(char type, QString line)
{
    listeStat.clear();

    ard->blockSignals(true);

    listeStat = MCB->spec(ADC);

    if(listeStat.count() < 2)
    {
        qDebug() << "Erreur listeStat";
        return;
    }

    liveTime = QString::number(listeStat.at(0).toDouble(), 'f', 2);
    realTime = QString::number(listeStat.at(1).toDouble(), 'f', 2);

    switch(type){
        case('I'):
            spectreGraph->setTitle("<center>"+g.nomFichier+"</center><br>"+
                               QString::number(line.toDouble()/g.facteurCharge, 'f', 3)+"/"+QString::number(g.charge)+" "+"µC");
            labelStat->setText("real time: "+realTime+"\nlive time: "+liveTime);
            break;
        case('Q'):
            temps = tempsEcoule + timer->interval() - timer->remainingTime();
            qDebug() << "temps" << temps;
            qDebug() << "tempsEcoule" << tempsEcoule;
            qDebug() << "timer->interval()" << timer->interval();
            qDebug() << "timer->remainingTime()" << timer->remainingTime();
            spectreGraph->setTitle("<center>"+g.nomFichier+"</center><br>"+
                               QString::number(temps/60000)+":"+
                               QString::number(temps%60000/1000).rightJustified(2,'0')+
                               "/"+QString::number(static_cast<int>(g.charge*60.0)/60)+
                               ":"+QString("%1").arg(QString::number(static_cast<int>(g.charge*60.0)%60),2,'0')+" min");
            labelStat->setText("real time: "+realTime+"\nlive time: "+liveTime);
            labelCourant->setText(QString::number(line.toDouble()/g.facteurCharge, 'f', 3)+" µC\n"
                                  +QString::number((line.toDouble()/g.facteurCharge-chargeTemporaire)/(
                                  tempsTotal.elapsed()-tempsTemporaire)*1e6, 'f', 1)+" nA");
            break;
        case('M'):
            spectreGraph->setTitle("<center>"+g.nomFichier+"</center><br>"+
                               QString::number(line.toInt()/60)+":"+
                               QString::number(line.toInt()%60).rightJustified(2,'0')+
                               "/"+QString::number(static_cast<int>(g.charge*60.0)/60)+
                               ":"+QString("%1").arg(QString::number(static_cast<int>(g.charge*60.0)%60),2,'0')+" min");
            labelStat->setText("real time: "+realTime+"\nlive time: "+liveTime);
            break;
        default:
            labelStat->setText("real time: "+realTime+"\nlive time: "+liveTime);
    }

    fsSerieSpectre->clear();
    for (int i=0; i<=1023; i++)
    {
        if(ADC[i]<1) fsSerieSpectre->append(QPoint(i, ADC[i]+0.01));
        else fsSerieSpectre->append(QPoint(i, ADC[i]));
    }

    for (int i=static_cast<int>(axeX->min()); i<=static_cast<int>(axeX->max()); i++)
    {
        if(ADC[i]>ymax) ymax = 1.1*ADC[i]+0.5;
    }

    if(zoomActif && ymax>axeY->max())
    {
        if(!boolLogRBS) axeY->setRange(0, ymax);
        else axeLogY->setRange(0.9, ymax);
    }

    if(tempsListModeTimeout)
    {
        QString nomfichierList = g.nomFichier;
        nomfichierList.chop(4);
        nomfichierList += "-" + QString::number(g.tempsListMode*indexListMode) + ".dat";

        qDebug() << g.dernierRepertoire+"/"+nomfichierList;

        QFile fileListMode(g.dernierRepertoire+"/"+nomfichierList);
        bool ok = fileListMode.open(QIODevice::WriteOnly);
        if(!ok)
        {
            QMessageBox msgBox;
            msgBox.setText("Impossible d'ouvrir """ + nomfichierList + """");
            msgBox.exec();
        }

        for(int i=0; i<1024; i++)
        {
            fileListMode.write(QString::number(i).toLatin1()+"\t"
                                   +QString::number(fsSerieSpectre->at(i).y(),'f',0).toLatin1()+"\n");
        }
        fileListMode.close();
        tempsListModeTimeout = false;
    }

    //  list mode ---------------------------------------
    if(g.listMode)
    {
        for(int i=0; i<1024; i++)
        {
            comptesListMode = fsSerieSpectre->at(i).y() - listModeTemp[i];
            listModeTemp[i] = fsSerieSpectre->at(i).y();

            for(int j=0; j<comptesListMode; j++)
            {
                fichierListMode->write(QString::number(i).toLatin1()+"\n");
            }
        }
    }
    // ---------------------------------------------------

    if(g.fichierCourant)
    {
        fichierCourant->write(QString::number(tempsTotal.elapsed()/1000.0, 'f', 1).toLatin1()+" s    "+
                              QString::number((line.toDouble()/g.facteurCharge-chargeTemporaire)/
                              (tempsTotal.elapsed()-tempsTemporaire)*1e6).toLatin1()+" nA\n");
    }

    tempsTemporaire = tempsTotal.elapsed();
    chargeTemporaire = line.toDouble()/g.facteurCharge;
    ard->blockSignals(false);
    QApplication::processEvents();
}

void fenetreSpectre::start()
{
    connect(boutonStop, SIGNAL(clicked()), this, SLOT(stop()));
    spectreGraph->setTitle("");
    g.stop = false;
    MCB->start();
    qDebug() << "fenetrespectre Start";

    if(!timer->isActive()) timer->start(1000);

    acquisitionEnCours = true;
}

void fenetreSpectre::lireSpectre()
{
    if(mesureEnCours) chartUpdate('Q', "");
    else chartUpdate('0', "");
}

void fenetreSpectre::stop()
{
    MCB->stop();
    qDebug() << "fenetrespectre Stop";

    ard->pause();
    tempsEcoule += timer->interval() - timer->remainingTime();
    int tempsRestant = timer->remainingTime();
    timer->stop();

    if(acquisitionEnCours)
    {
        if(mesureEnCours)
        {
            QMessageBox msgBox;
            msgBox.setText("Enregistrer le spectre ?");
            msgBox.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
            msgBox.setDefaultButton(QMessageBox::Save);
            int ret = msgBox.exec();

            if(ret==QMessageBox::Cancel)
            {
                MCB->start();
                ard->pause();
                timer->start(tempsRestant);
                tempsTotal.restart();
                return;
            }
            if(ret==QMessageBox::Discard)
            {
                enregistrerFichier = false;
                ard->pause();
            }
        }

        if(!MCB->RBSactif)
        {
            boutonClear->setDisabled(false);
            boutonEnregistrer->setDisabled(false);
            acquisitionEnCours = false;
        }
    }

    disconnect(boutonStop, SIGNAL(clicked()), this, SLOT(stop()));
    ard->stop();
}

void fenetreSpectre::effacer(QString fenetre)
{
    if(fenetre=="RBS")
    {
        MCB->clear();
        fsSerieSpectre->clear();
        xmax = 1023;
        ymax = 10.0;
        axeX->setRange(0, 1023);
        axeY->setRange(0, ymax);
        axeLogY->setRange(0.8, ymax);
        labelStat->setText("real time:\nlive time:");
    }

    qDebug() << "fenetrespectre Start";
}

void fenetreSpectre::enregistrer()
{
    enregistrerFichiers();
}

void fenetreSpectre::axeLog(QString fenetre)
{
    if(fenetre=="RBS")
    {
        if(!boolLogRBS)
        {
            spectreGraph->removeAxis(axeY);
            spectreGraph->addAxis(axeLogY, Qt::AlignLeft);
            fsSerieSpectre->attachAxis(axeLogY);
            boolLogRBS = true;
        }
        else
        {
            spectreGraph->removeAxis(axeLogY);
            spectreGraph->addAxis(axeY, Qt::AlignLeft);
            fsSerieSpectre->attachAxis(axeY);
            boolLogRBS = false;
        }
    }
}

void mwChartView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::RightButton) contextMenu.exec(QCursor::pos());

    if (event->button() == Qt::LeftButton)
    {
        QChartView::mouseReleaseEvent(event);
        emit zoom();
    }
}

void fenetreSpectre::zoomReset(QString fenetre)
{
    if(fenetre=="RBS")
    {
        xmax = 1023;
        ymax = 10.0;
        axeY->setTickCount(5);

        if(fsSerieSpectre->count()>0)
        for(int i=0; i<1024; i++)
        {
            if(fsSerieSpectre->at(i).y() > ymax) ymax = fsSerieSpectre->at(i).y()*1.05;
        }

        axeX->setRange(0, 1023);
        if(!boolLogRBS) axeY->setRange(0, ymax);
        else axeLogY->setRange(0.8, ymax);
    }
}

void mwChartView::mouseMoveEvent(QMouseEvent *event)
{
    QChartView::mouseMoveEvent(event);

    QPointF position = chart()->mapToValue(mapToScene(event->pos()));

    emit positionSouris(position, true);

    update();
}

void fenetreSpectre::positionSouris(const QPointF &point, bool)
{
    if((point.x()<=fsSerieSpectre->count()+1 && point.x()>=axeY->min()+1 && point.y()<=axeY->max() && point.y()>=axeY->min()) && fsSerieSpectre->count()!=0)
    {
        labelPosX->setText(QString::number(static_cast<int>(point.x()))
                           +", "+QString::number(fsSerieSpectre->at(qRound(point.x())).y()));
    }
    else labelPosX->setText("");
}

void fenetreSpectre::zoom()
{
    qDebug() << "zoom";
    axeY->setMin(0);
    ymax = axeY->max();
    xmin = axeX->min();
    xmax = axeX->max();

    if(!boolLogRBS)
    {
        if(axeY->max()<1)
        {
            axeY->setMax(1);
            axeY->setTickCount(2);
        }
    }
    else axeLogY->setMax(1);
}

void fenetreSpectre::closeEvent(QCloseEvent *bar)
{

    timer->stop();

    QMessageBox::StandardButton reponse;

    if(acquisitionEnCours == true)
    reponse = QMessageBox::question(this, "Quitter",
                                "Voulez-vous quitter ?",
                                QMessageBox::Yes|QMessageBox::No, QMessageBox::No);
    else
    {
        disconnect(boutonEnregistrer, SIGNAL(clicked()), this, SLOT(enregistrer()));
        emit fermetureFenetreSpectre();
        bar->accept();
        return;
    }

    if(reponse  == QMessageBox::No)
    {
        timer->start();
        bar->ignore();
        return;
    }

    disconnect(boutonEnregistrer, SIGNAL(clicked()), this, SLOT(enregistrer()));

    stop();
    acquisitionEnCours = false;
    emit fermetureFenetreSpectre();
    bar->accept();
}

void fenetreSpectre::mesurer()
{
    timer->stop();
    QStringList listeStat = {"", ""};
    QStringList files;
    QFile *fichierSpectre;
    QMessageBox question;
    bool annulation;

    enregistrerFichier = true;
    g.monitorerCourant = true;
    indexListMode = 0;
    tempsTemporaire = 0;
    chargeTemporaire = 0.0;
    description = "";

    dialog_mesure dlgMes(nullptr);

    dlgMes.move(400,200);

    annulation = dlgMes.exec();

    if(!g.nomFichier.endsWith(".dat")) g.nomFichier+=".dat";

    if(!annulation) return;

    if(!QDir(g.dernierRepertoire).exists()) QDir().mkdir(g.dernierRepertoire);
    fichierSpectre = new QFile(g.dernierRepertoire+"/"+g.nomFichier);
    confirmationNomFichier(this, fichierSpectre);

    if(fichierSpectre->fileName()=="") return;

    if(g.fichierCourant)
    {
        QString nomFichierCourant = g.nomFichier;
        nomFichierCourant.chop(4);
        nomFichierCourant += "-courant.dat";
        fichierCourant = new QFile(g.dernierRepertoire+"/"+nomFichierCourant);
        bool ok = fichierCourant->open(QIODevice::WriteOnly);
        if(!ok)
        {
            QMessageBox msgBox;
            msgBox.setText("Impossible d'ouvrir """ + nomFichierCourant +""".");
            msgBox.exec();
        }

    }

    qDebug() << "nom de fichier: "+fichierSpectre->fileName();
    spectreGraph->setTitle("<center>"+g.nomFichier+"</center><br>");
    boutonStart->setVisible(false);
    boutonClear->setVisible(false);
    boutonEnregistrer->setVisible(false);
    boutonMesurer->setEnabled(false);

    MCB->stop();
    effacer("RBS");

    if(g.rotationContinue) ard->rotation();

    qDebug() << "g.tempsListMode = " << g.tempsListMode;
    if(g.tempsListMode!=0)
    {
        timerListMode = new QTimer(this);
        timerListMode->start(g.tempsListMode*1000);
        connect(timerListMode, SIGNAL(timeout()), this, SLOT(listModeTimeout()));
    }

    if(g.listMode)
    {
        for(int i=0;i<1024;i++) listModeTemp[i] = {0};
        fichierListMode = new QFile(g.dernierRepertoire+"/"+g.nomFichier.remove(".dat")+"-LM.dat");
        bool ok = fichierListMode->open(QIODevice::WriteOnly);
        if(!ok)
        {
            QMessageBox msgBox;
            msgBox.setText("Impossible d'ouvrir """ + fichierListMode->fileName() + """.");
            msgBox.exec();
        }
    }

    description = "%% Date: "+QDate::currentDate().toString("dd-MM-yyyy").toLatin1()+"\n"+
                  "%% Heure de départ: "+QTime::currentTime().toString("hh:mm:ss").toLatin1()+"\n";

    qDebug() << g.nomFichier + " : acquisition démarrée";
    qDebug() << "type: " << g.type;

    MCB->start();
    g.stop = false;
    acquisitionEnCours = true;
    mesureEnCours = true;

    connect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(chartUpdate(char,QString)));
    connect(ard, SIGNAL(finIntegration(char,QString)), this, SLOT(fenetreFinIntegration(char,QString)));
    connect(boutonStop, SIGNAL(clicked()), this, SLOT(stop()));

    lancerMesure(g.type, g.charge);

    disconnect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(chartUpdate(char,QString)));
    disconnect(ard, SIGNAL(finIntegration(char,QString)), this, SLOT(fenetreFinIntegration(char,QString)));
    disconnect(boutonStop, SIGNAL(clicked()), this, SLOT(stop()));

    g.monitorerCourant = false;

    if(g.tempsListMode!=0)
    {
        timerListMode->stop();
        disconnect(timerListMode, SIGNAL(timeout()), this, SLOT(listModeTimeout()));
        tempsListModeTimeout = false;
        g.tempsListMode = 0;
    }

    MCB->stop();

    acquisitionEnCours = false;
    mesureEnCours = false;

    boutonStart->setVisible(true);
    boutonClear->setVisible(true);
    boutonEnregistrer->setVisible(true);
    boutonMesurer->setEnabled(true);

    if(g.listMode) fichierListMode->close();
    if(g.fichierCourant) fichierCourant->close();

    if(!enregistrerFichier) return;

    if(g.type=='I') description += "%% Charge réglée: "+QString::number(g.charge).toLatin1()+" µC\n";

    description += "%% Heure de fin: "+QTime::currentTime().toString("hh:mm:ss").toLatin1()+"\n"
        + "%% Phi: "+QString::number(angle.PHI/100.0)+"°\n"
        + "%% Thêta: "+QString::number(angle.THETA/100.0)+"°\n"
        + "%% Psi: "+QString::number(angle.PSI/100.0)+"°\n"
        + "%% Z: "+QString::number(angle.Z/100.0)+" mm\n"
        + "%% Charge mesurée: "+QString::number(g.chargeMesuree.toDouble()/g.facteurCharge).toLatin1()+" µC\n"
        + "%% Courant moyen: "+QString::number(g.chargeMesuree.toDouble()/g.facteurCharge/tempsTotal.elapsed()*1e6, 'f', 1)+" nA\n";

    listeStat = MCB->spec(spectreADC);

    if(listeStat.count() >= 2)
    {
        liveTime = QString::number(listeStat.at(0).toDouble(), 'f', 2);
        realTime = QString::number(listeStat.at(1).toDouble(), 'f', 2);
    }

    description += "%% Live time : "+liveTime+" s\n"
        + "%% Real time : "+realTime+" s\n"
        + "\n";
    qDebug() << "Description: " << description;

    bool ok = fichierSpectre->open(QIODevice::WriteOnly);
    if(!ok)
    {
        QMessageBox msgBox;
        msgBox.setText("Impossible d'ouvrir """ + g.nomFichier + """.");
        msgBox.exec();
    }

    fichierSpectre->write(description.toLatin1());
    for(int k=0; k<=1023; k++)
    {
        fichierSpectre->write(QString::number(k).toLatin1()+" "+
                              QString::number(static_cast<int>(spectreADC[k])).toLatin1()+" "+"\n");
    }
    fichierSpectre->close();

    QFileInfo fichier(g.dernierRepertoire+"/"+g.nomFichier);

    files.clear();

    QPixmap p = chartV->grab();
    QOpenGLWidget *glWidget  = chartV->findChild<QOpenGLWidget*>();
    if(glWidget){
        QPainter painter(&p);
        QPoint d = glWidget->mapToGlobal(QPoint())-chartV->mapToGlobal(QPoint());
        painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
        painter.drawImage(d, glWidget->grabFramebuffer());
        painter.end();
    }
    p.save("c:/MoteursQt/graphique.png", "PNG");
    files.append("c:/MoteursQt/graphique.png");

    files.append(fichier.absoluteFilePath());
    qDebug() << "Fichier: " << fichier.absoluteFilePath();

    if(listeAdresses->valideCourriel(g.courriel) && g.courriel!="")
    {
        if(!listeAdresses->listeAdresses.contains(g.courriel)) listeAdresses->listeAdresses.append(g.courriel);

        Smtp* smtp = new Smtp("Tandetron.RBS@gmail.com", g.mdpGoogle, "smtp.gmail.com", 465);
        if(!files.isEmpty())
            smtp->sendMail("Tandetron.RBS@gmail.com", g.courriel, fichier.fileName(), description, files);
        else
            smtp->sendMail("Tandetron.RBS@gmail.com", g.courriel, "Progression", "Corps du message");
    }
    else qDebug() << "Pas d'adresse courriel";
}

void fenetreSpectre::zoomVerticalAuto(bool checked)
{
    if(checked) zoomActif = true;
    else zoomActif = false;
}

void fenetreSpectre::fenetreFinIntegration(char type, QString line)
{
    if(line.contains('f')) g.chargeMesuree = line.mid(line.indexOf('f')+1);
    else g.chargeMesuree = line;

    chartUpdate(type, g.chargeMesuree);
    qDebug() << "Charge Mesurée = "+g.chargeMesuree;
}

void fenetreSpectre::listModeTimeout()
{
    tempsListModeTimeout = true;
    indexListMode++;
    qDebug() << "tempsListTimeOut = true";
}

void fenetreSpectre::tempsIntegrationStop()
{
    emit finIntegration();
}

void fenetreSpectre::lancerMesure(char type, double charge)
{
    tempsEcoule = 0;
    tempsTotal.restart();

    // connect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(chartUpdate(char,QString)));
    // connect(ard, SIGNAL(finIntegration(char,QString)), this, SLOT(fenetreFinIntegration(char,QString)));

    if(type=='I')
    {
        ard->integre('I', charge);
        fenetreFinIntegration('I', g.chargeMesuree);
    }
    else
    {
        timer->setSingleShot(true);
        connect(timer, SIGNAL(timeout()), ard, SLOT(stop()));
        timer->start(charge*60000.0);
        ard->integre('Q', 2000000.0);
        timer->stop();
        timer->setSingleShot(false);
        fenetreFinIntegration('Q', g.chargeMesuree);
    }

    // disconnect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(chartUpdate(char,QString)));
    // disconnect(ard, SIGNAL(finIntegration(char,QString)), this, SLOT(fenetreFinIntegration(char,QString)));
}

void fenetreSpectre::enregistrerFichiers()
{
    QString fileName = QFileDialog::getSaveFileName(this,
        tr("Enregistrer le spectre"), "",
        tr("*.dat;;Tous les fichiers (*)"));

    if (fileName.isEmpty())
        return;
    else {
        QFile file(fileName);
        if (!file.open(QIODevice::WriteOnly)) {
            QMessageBox::information(this, tr("Impossible d'ouvrir le fichier"),
                file.errorString());
            return;
        }

        file.write(QString("%% Phi: "+QString::number(angle.PHI/100.0)+"°\n").toLatin1());
        file.write(QString("%% Psi: "+QString::number(angle.PSI/100.0)+"°\n").toLatin1());
        file.write(QString("%% Theta: "+QString::number(angle.THETA/100.0)+"°\n").toLatin1());
        file.write(QString("%% Z: "+QString::number(angle.Z/100.0)+"°\n").toLatin1());
        file.write(QString("%% Live time : "+liveTime+" s\n%% Real time : "+realTime+" s\n").toLatin1());
        for(int i=0; i<1024; i++)
        {
            file.write(QString::number(i).toLatin1()+"\t"
                       +QString::number(fsSerieSpectre->at(i).y(),'f',0).toLatin1()+"\n");
        }
        file.close();
    }
}
