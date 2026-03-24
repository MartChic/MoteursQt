#include <QtMath>
#include <QCursor>
#include "dialog_canalisation.h"
#include "ui_dialog_canalisation.h"
#include "dialogrockingconfirmation.h"
#include "barreprogres.h"
#include "smtp.h"
#include "arduino.h"
#include "mcblibusb.h"
#include "dialog_marges.h"
#include "dialog_matricecanalisation.h"
#include "globales.h"
#include "lorentz.cpp"

#define PI 3.14159265

extern arduino *ard;
extern MCBlibusb *MCB;

myChartView::myChartView(QChart *chart, QWidget *parent) :
    QChartView(chart, parent)
{
    setRubberBand(QChartView::RectangleRubberBand);
    rubberBand = this->findChild<QRubberBand *>();
    setMouseTracking(true);
}

static bool mesureCanalisation = false;
static int nombreCanaux = 0;
static double theta[15] = { };
static double phi[15] = { };
static int plan = 0;
static QLineSeries *plan1;
static QLineSeries *plan2;
static QLineSeries *plan3;
static QLineSeries *plan4;
static QLineSeries *seriesCanalisation;
static QValueAxis *axisX;
static QValueAxis *axisY;

Dialog_canalisation::Dialog_canalisation(QWidget *parent) : QDialog(parent),
    ui(new Ui::Dialog_canalisation)
{
    ui->setupUi(this);

    QGridLayout *layout = new QGridLayout();

    seriesCanalisation = new QLineSeries();
    plan1 = new QLineSeries();
    plan2 = new QLineSeries();
    plan3 = new QLineSeries();
    plan4 = new QLineSeries();

    g.xmin = 0;
    g.xmax = 480;
    g.ymin = 0;
    g.ymax = 10;

    QGridLayout *layoutCanalisation = new QGridLayout();

    chart->legend()->hide();

    axisX = new QValueAxis();
    axisY = new QValueAxis();
    axisX->setLabelFormat("%d");
    axisY->setLabelFormat("%d");
    axisX->setRange(g.xmin, g.xmax);
    axisY->setRange(g.ymin, g.ymax);
    axisX->setTitleText("Position");
    axisY->setTitleText("Comptes");
    chart->addAxis(axisX, Qt::AlignBottom);
    chart->addAxis(axisY, Qt::AlignLeft);
    chart->layout()->setContentsMargins(0,0,0,0);
    chart->setMargins(QMargins(0,0,0,0));
    chart->setBackgroundRoundness(0);
    chart->setAcceptHoverEvents(true);

    chartCanalisation->addAxis(new QValueAxis, Qt::AlignBottom);
    chartCanalisation->addAxis(new QValueAxis, Qt::AlignLeft);
    chartCanalisation->legend()->hide();
    chartCanalisation->addSeries(plan1);
    chartCanalisation->addSeries(plan2);
    chartCanalisation->addSeries(plan3);
    chartCanalisation->addSeries(plan4);
    chartCanalisation->createDefaultAxes();
    chartCanalisation->axes(Qt::Horizontal).at(0)->setRange(-2, 2);
    chartCanalisation->axes(Qt::Vertical).at(0)->setRange(-2, 2);
    chartCanalisation->axes(Qt::Horizontal).at(0)->setTitleText("Phi");
    chartCanalisation->axes(Qt::Vertical).at(0)->setTitleText("Theta");
    chartCanalisation->layout()->setContentsMargins(0,0,0,0);
    chartCanalisation->setMargins(QMargins(0,0,0,0));
    chartCanalisation->setBackgroundRoundness(0);

    series = new QLineSeries();
    for (int i=0; i<=480; i++) series->append(i,0);

    chartView = new myChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    chartView->setCursor(Qt::CrossCursor);

    chartView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(chartView, SIGNAL(customContextMenuRequested(const QPoint &)),
            chartView, SLOT(ShowContextMenu(const QPoint &)));

    chartCanalisationView = new QChartView(chartCanalisation);
    chartCanalisationView->setRenderHint(QPainter::Antialiasing);

    layout->addWidget(chartView);
    layoutCanalisation->addWidget(chartCanalisationView);

    ui->graphicsView->setLayout(layout);
    ui->graphicsViewCanalisation->setLayout(layoutCanalisation);

    ui->lineEdit_amplitude->setText(toString(g.amplitude, 2));
    ui->lineEdit_pas->setText(toString(g.pas, 2));
    ui->lineEdit_fluence->setText(QString::number(g.fluence));
    ui->lineEdit_min->setText(QString::number(g.min));
    ui->lineEdit_max->setText(QString::number(g.max));
    ui->labelPhi->setText(toString(angle.PHI/100.0, 2)+"°");
    ui->labelTheta->setText(toString(angle.THETA/100.0, 2)+"°");
    ui->labelPsi->setText(toString(angle.PSI/100.0, 2)+"°");
    ui->lineEdit_amplitude->setFocus();
    ui->radioButtonTemps->setChecked(false);
    ui->radioButtonCharge->setChecked(true);
    ui->labelPosX->setText("");

    ui->editCourriel->setCompleter(listeAdresses->fileEditCompleter);
    ui->editCourriel->setText(g.courriel);

    connect(chartView, SIGNAL(positionSouris(const QPointF &, bool)), this, SLOT(positionSouris(const QPointF &, bool)));
    connect(chartView, SIGNAL(mwEffacerPics(bool)), this, SLOT(effacerPics(bool)));
    connect(chartView, SIGNAL(mwEnregistrerMesure()), this, SLOT(enregistrerMesure()));
    connect(chartView, SIGNAL(mwRechargerMesure()), this, SLOT(rechargerMesure()));
    connect(chartView, SIGNAL(mwMarges()), this, SLOT(changerMarges()));
    connect(chartView, SIGNAL(mwSmooth()), this, SLOT(smooth()));
    connect(chartView, SIGNAL(mwBornesCanalisation()), this, SLOT(changerBornesCanalisation()));
    connect(listeAdresses->fileEditCompleter, SIGNAL(activated(QString)), this, SIGNAL(adresseReglee(QString)));
}

Dialog_canalisation::~Dialog_canalisation()
{
    nombreCanaux = 0;
    comptesCan = 0;
    delete ui;
}

void Dialog_canalisation::on_boutonGo_clicked()
{
    qDebug() << "Mesure de canalisation";
    int i = 0;
    comptesCan = 0;
    effacerPics();
    chart->removeAllSeries();
    series = new QLineSeries();
    chart->addSeries(series);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
    series->clear();

    ui->boutonGo->setText("Stop");
    ui->boutonGo->setIcon(QIcon());
    disconnect(ui->boutonGo, SIGNAL(clicked()), this, SLOT(on_boutonGo_clicked()));
    connect(ui->boutonGo, SIGNAL(clicked()), this, SLOT(canStop()));
    ui->boutonCanalisation->setDisabled(true);
    ui->Rocking->setDisabled(true);

    g.amplitude = ui->lineEdit_amplitude->text().toDouble();
    g.pas = ui->lineEdit_pas->text().toDouble();
    fluenceInt = ui->lineEdit_fluence->text().toDouble()/1000.0;
    g.min = ui->lineEdit_min->text().toInt();
    g.max = ui->lineEdit_max->text().toInt();
    amplitudeInt = qRound(g.amplitude*100);
    pasInt = qRound(g.pas*100);
    phiInit = angle.PHI;
    thetaInit = angle.THETA;
    psiInit = angle.PSI;
    char typeIntegration;
    double fluenceIntegration;
    g.ymin = 0;

    if(ui->radioButtonCharge->isChecked())
    {
        typeIntegration = 'I';
        fluenceIntegration = ui->lineEdit_fluence->text().toDouble()/1000.0;
        ui->labelDecompte->setText("Charge");
    }
    else
    {
        typeIntegration = 'M';
        fluenceIntegration = ui->lineEdit_fluence->text().toDouble();
        ui->labelDecompte->setText("Secondes");
    }

    if(!verifier(amplitudeInt, pasInt)) return;

    nombreCanaux = 0;
    typeRocking = "Canalisation";

    ard->deplace(QString::number(-g.amplitude), "C");
    ard->deplace(QString::number(-g.amplitude), "T");

    g.xmax = 8*amplitudeInt/pasInt;

    chartView->chart()->axes(Qt::Horizontal).first()->setRange(0, g.xmax);
    chartCanalisationView->chart()->axes(Qt::Horizontal).first()->setRange(-g.amplitude, g.amplitude);
    chartCanalisationView->chart()->axes(Qt::Vertical).first()->setRange(-g.amplitude, g.amplitude);
    chartCanalisationView->repaint();

    MCB->stop();
    MCB->clear();

    mesureCanalisation = true;
    g.monitorerCourant = true;

    g.ymax = 10;

    for (i=-amplitudeInt; i<amplitudeInt; i+=pasInt)
    {
        readSpec(typeIntegration, fluenceIntegration);
        if(canalisationStop)
        {
            ifCanalisationStop();
            return;
        }
        ard->deplace(QString::number(g.pas), "C");
    }

    for (i=-amplitudeInt; i<amplitudeInt; i+=pasInt)
    {
        readSpec(typeIntegration, fluenceIntegration);
        if(canalisationStop)
        {
            ifCanalisationStop();
            return;
        }
        ard->deplace(QString::number(g.pas), "T");
    }

    for (i=amplitudeInt; i>-amplitudeInt; i-=pasInt)
    {
        readSpec(typeIntegration, fluenceIntegration);
        if(canalisationStop)
        {
            ifCanalisationStop();
            return;
        }
        ard->deplace(QString::number(-g.pas), "C");
    }

    for (i=amplitudeInt; i>=-amplitudeInt; i-=pasInt)
    {
        readSpec(typeIntegration, fluenceIntegration);
        if(canalisationStop)
        {
            ifCanalisationStop();
            return;
        }
        if(i != -amplitudeInt) ard->deplace(QString::number(-g.pas), "T");
    }

    g.monitorerCourant = false;

    ard->deplace(toString(((phiInit-angle.PHI)/100.0),2), "C");
    ard->deplace(toString(((thetaInit-angle.THETA)/100.0),2), "T");

    WriteCanalisation();

    double ymin = g.ymax;
    for(i=0; i<comptesCan; i++)
    {
        if(comptesCanalisation[i]<ymin) ymin = comptesCanalisation[i];
    }
    chartView->chart()->axes(Qt::Vertical).first()->setRange(ymin*0.95, g.ymax);

    g.courriel = ui->editCourriel->text();
    if(g.courriel!="")
    {
        files.clear();
        arguments.clear();

        zip = new QProcess(parent);

        arguments << "d" << "c:/MoteursQt/canalisation-données.zip" << "*" << "-r";
        zip->start("C:/Program Files/7-Zip/7z.exe", arguments);
        zip->waitForFinished();

        QPixmap p = ui->graphicsView->grab();
        QOpenGLWidget *glWidget  = ui->graphicsView->findChild<QOpenGLWidget*>();
        if(glWidget){
            QPainter painter(&p);
            QPoint d = glWidget->mapToGlobal(QPoint())-ui->graphicsView->mapToGlobal(QPoint());
            painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            painter.drawImage(d, glWidget->grabFramebuffer());
            painter.end();
        }
        p.save("c:/MoteursQt/graphique.png", "PNG");
        files.append("c:/MoteursQt/graphique.png");
        files.append("c:/MoteursQt/canalisation-données.zip");

        Smtp* smtp = new Smtp("Tandetron.RBS@gmail.com", g.mdpGoogle, "smtp.gmail.com", 465);
        smtp->sendMail("Tandetron.RBS@gmail.com", g.courriel, u8"Canalisation terminée", "Canalisation terminée", files);
    }

    ui->boutonGo->setText("");
    ui->boutonGo->setIcon(QIcon(":/images/balayage"));
    disconnect(ui->boutonGo, SIGNAL(clicked()), this, SLOT(canStop()));
    connect(ui->boutonGo, SIGNAL(clicked()), this, SLOT(on_boutonGo_clicked()));
    ui->boutonCanalisation->setDisabled(false);
    ui->Rocking->setDisabled(false);
    canalisationStop = false;

    return;
}

void Dialog_canalisation::updateGraphique(char type, QString line)
{
    double charge = line.simplified().toDouble();

    if(type=='I') ui->labelComptes->setText(QString::number(charge/g.facteurCharge*1000.0,'f',2)+" nC");
    else ui->labelComptes->setText(QString::number(static_cast<int>(charge)));
}

void Dialog_canalisation::effacerPics(bool effacerFits)
{
    nombreCanaux = 0;
    plan = 0;

    plan1->clear();
    plan2->clear();
    plan3->clear();
    plan4->clear();

    seriesCanalisation->clear();

    chartView->updateScene(QList<QRectF>{chartView->rect()});

    seriesCanalisation = new QLineSeries();

    if(effacerFits) chartView->removeFits();
}

void myChartView::mouseMoveEvent(QMouseEvent *event)
{

    QChartView::mouseMoveEvent(event);

    position = chart()->mapToValue(mapToScene(event->pos()));

    emit positionSouris(position, true);
    repaint();
}

void myChartView::ShowContextMenu(const QPoint &pos)
{
    QMenu contextMenu(this);

    QAction action1("Recharger une mesure", this);
    QAction action2("Enregistrer", this);
    QAction action3("Dézoomer", this);
    QAction action4("Effacer la sélection des pics", this);
    QAction action5("Marges", this);
    QAction action6("Lisser", this);
    QAction action7("Bornes de canalisation", this);
    connect(&action1, SIGNAL(triggered()), this, SIGNAL(mwRechargerMesure()));
    connect(&action2, SIGNAL(triggered()), this, SIGNAL(mwEnregistrerMesure()));
    connect(&action3, SIGNAL(triggered()), this, SLOT(dezoomer()));
    connect(&action4, SIGNAL(triggered()), this, SIGNAL(mwEffacerPics()));
    connect(&action5, SIGNAL(triggered()), this, SIGNAL(mwMarges()));
    connect(&action6, SIGNAL(triggered()), this, SIGNAL(mwSmooth()));
    connect(&action7, SIGNAL(triggered()), this, SIGNAL(mwBornesCanalisation()));
    contextMenu.addAction(&action1);
    contextMenu.addAction(&action2);
    contextMenu.addAction(&action3);
    contextMenu.addAction(&action4);
    contextMenu.addAction(&action5);
    contextMenu.addAction(&action6);
    contextMenu.addAction(&action7);

    contextMenu.exec(mapToGlobal(pos));
}

void myChartView::mousePressEvent(QMouseEvent *event)
{
    if(event->modifiers() & Qt::ControlModifier || event->button()!=Qt::LeftButton) return;
    else QChartView::mousePressEvent(event);
}

double myChartView::fitPic(QPoint rb_tl, QPoint rb_br)
{
    QLineSeries *serieFit = new QLineSeries;
    QLineSeries *serie = qobject_cast<QLineSeries*>(chart()->series().at(0));

    int xmin = int((chart()->mapToValue(mapToScene(rb_tl))).x());
    int xmax = int((chart()->mapToValue(mapToScene(rb_br))).x()+.5);

    for(int i=0; i<serie->count(); i++) serieFit->append(serie->at(i));
    serieFit->removePoints(0, xmin);
    serieFit->removePoints(xmax-xmin, serieFit->count()-(xmax-xmin));
    if(serieFit->count()<4) return -1.0;

    QLineSeries *serieLorentz = new QLineSeries();

    double mu = 0.0;

    mu = fitLorentzian(serieFit, serieLorentz);

    picFitte[plan] = true;

    chart()->addSeries(serieLorentz);
    serieLorentz->attachAxis(axisX);
    serieLorentz->attachAxis(axisY);

    return mu;
}

void myChartView::mouseReleaseEvent(QMouseEvent *event)
{
    if(event->button()==Qt::RightButton) return;

    if(event->modifiers()==Qt::NoModifier)
    {
        QChartView::mouseReleaseEvent(event);
        return;
    }

    double positionClic;

    if((event->modifiers()==Qt::ShiftModifier) && mesureCanalisation && nombreCanaux<8)
    {
        QPoint rb_tl = rubberBand->geometry().topLeft();
        QPoint rb_br = rubberBand->geometry().bottomRight();
        positionClic = fitPic(rb_tl, rb_br);
        if(positionClic<0)
        {
            QChartView::mouseReleaseEvent(event);
            return;
        }
        ajouterPic(positionClic);
        QChartView::mouseReleaseEvent(event);
        dezoomerAjuste();
        return;
    }

    if(!mesureCanalisation || nombreCanaux==8 || (event->button()!=Qt::LeftButton) || !(event->modifiers() & Qt::ControlModifier))
    {
        QChartView::mouseReleaseEvent(event);
        dezoomerAjuste();
        ajouterPic(chart()->mapToValue(mapToScene(event->pos())).x());
        return;
    }

    // tracerPlansCanalisation(chart()->mapToValue(mapToScene(event->pos())).x());
}

void myChartView::ajouterPic(double positionClic)
{
    nombreCanaux++;

    pointsCanaux[nombreCanaux] = positionClic;

    if (pointsCanaux[nombreCanaux]<(2*g.amplitude/g.pas))
    {
        phi[plan] = (pointsCanaux[nombreCanaux]-(g.amplitude/g.pas))*g.pas;
        theta[plan] = -g.amplitude;
    }
    else if (pointsCanaux[nombreCanaux]<(4*g.amplitude/g.pas))
    {
        phi[plan] = g.amplitude;
        theta[plan] = (pointsCanaux[nombreCanaux]-(3*g.amplitude/g.pas))*g.pas;
    }
    else if (pointsCanaux[nombreCanaux]<(6*g.amplitude/g.pas))
    {
        phi[plan] = -(pointsCanaux[nombreCanaux]-(5*g.amplitude/g.pas))*g.pas;
        theta[plan] = g.amplitude;
    }
    else
    {
        phi[plan] = -g.amplitude;
        theta[plan] = -(pointsCanaux[nombreCanaux]-(7*g.amplitude/g.pas))*g.pas;
    }
    seriesCanalisation->append(phi[plan], theta[plan]);

    switch ( plan )
    {
    case 0:
    case 1:
        plan1->append(phi[plan], theta[plan]);
        break;
    case 2:
    case 3:
        plan2->append(phi[plan], theta[plan]);
        break;
    case 4:
    case 5:
        plan3->append(phi[plan], theta[plan]);
        break;
    case 6:
    case 7:
        plan4->append(phi[plan], theta[plan]);
        break;
    }

    plan++;

    chart()->update();
}

void myChartView::reorganiser()
{
    double pointsCanauxTemp[9] = { };

    int n = sizeof(pointsCanaux) / sizeof(pointsCanaux[0]);

    std::sort(pointsCanaux, pointsCanaux+n);

    pointsCanauxTemp[1] = pointsCanaux[1];
    pointsCanauxTemp[2] = pointsCanaux[5];
    pointsCanauxTemp[3] = pointsCanaux[2];
    pointsCanauxTemp[4] = pointsCanaux[6];
    pointsCanauxTemp[5] = pointsCanaux[3];
    pointsCanauxTemp[6] = pointsCanaux[7];
    pointsCanauxTemp[7] = pointsCanaux[4];
    pointsCanauxTemp[8] = pointsCanaux[8];

    for(int i=0; i<=8; i++) pointsCanaux[i] = pointsCanauxTemp[i];

    emit mwEffacerPics(false);

    for(int i=1; i<=8; i++) ajouterPic(pointsCanaux[i]);

    chart()->update();
}

void Dialog_canalisation::trouverDirectionCanalisation()
{
    chartView->reorganiser();
    int i,j = 0;
    double ma = 0.0, mb = 0.0, ba = 0, bb = 0;
    double T[4] = {0};
    double P[4] = {0};

    theta[8] = theta[0];
    theta[9] = theta[1];
    phi[8] = phi[0];
    phi[9] = phi[1];

    for(i=0; i<=7; i+=2)
    {
        ma = (theta[i+1]-theta[i])/(phi[i+1]-phi[i]);
        mb = (theta[i+3]-theta[i+2])/(phi[i+3]-phi[i+2]);
        ba = theta[i]-ma*phi[i];
        bb = theta[i+2]-mb*phi[i+2];
        P[j] = (bb-ba)/(ma-mb);
        T[j] = (ma*bb-ba*mb)/(ma-mb);
        j++;
    }

    thetaCan = ((T[0]+T[1]+T[2]+T[3])/4);
    phiCan = ((P[0]+P[1]+P[2]+P[3])/4);
    psiCanA = atan(ma)*180/PI;
    psiCanB = atan(mb)*180/PI;
}

void myChartView::drawForeground(QPainter *painter, const QRectF &rect)
{
    Q_UNUSED(rect)

    painter->setPen(Qt::black);

    for(int i=1; i<=nombreCanaux; i++)
    {
        if(axisX->min()<pointsCanaux[i] && pointsCanaux[i]<axisX->max())
            painter->drawLine(chart()->mapToPosition(QPointF(pointsCanaux[i],axisY->min())),
                          chart()->mapToPosition(QPointF(pointsCanaux[i],axisY->max())));
    }
}

void Dialog_canalisation::WriteCanalisation(QString fichierCanalisation)
{
    QFile fileCanalisation(fichierCanalisation);

    if(!fileCanalisation.open(QIODevice::WriteOnly)) {
        QMessageBox::information(nullptr, "Écriture de "+fileCanalisation.fileName(), fileCanalisation.errorString());
    }
    else {
        fileCanalisation.write("[Canalisation]\n");
        fileCanalisation.write(QString::number(g.amplitude).toLatin1()+"\n");
        fileCanalisation.write(QString::number(g.pas).toLatin1()+"\n");
        for(int i=0; i<comptesCan; i++)
        {
            fileCanalisation.write(QString::number(comptesCanalisation[i]).toLatin1()+"\n");
        }
    }

    fileCanalisation.close();

    fileCanalisation.setFileName("c:/MoteursQt/canalisation-données.txt");
    if(!fileCanalisation.open(QIODevice::WriteOnly)) return;

    fileCanalisation.write("[Matrice]\n");
    fileCanalisation.write(QString::number(g.amplitude).toLatin1()+"\n");
    fileCanalisation.write(QString::number(g.pas).toLatin1()+"\n");

    for(int i=0; i<comptesCan; i++)
    {
        for(int j=0; j<1024; j++) fileCanalisation.write(QString::number(matriceSpectre[i][j]).toLatin1()+" ");
        fileCanalisation.write("\n");
    }

    fileCanalisation.close();

    return;
}

void Dialog_canalisation::on_boutonCanalisation_clicked()
{
    QMessageBox::StandardButton msg;
    trouverDirectionCanalisation();

    msg = QMessageBox::question(this, "Canalisation",
                                "Déplacer Phi de "+toString(phiCan, 2)+
                                "°, Theta de "+toString(thetaCan, 2)+"° ?\n"+
                                "Psi = "+toString(psiCanA, 2)+"; "+toString(psiCanB, 2),
                                QMessageBox::Yes|QMessageBox::No, QMessageBox::No);

    if(msg==QMessageBox::Yes)
    {
        ard->deplace(toString(phiCan, 2), "C");
        ard->deplace(toString(thetaCan, 2), "T");
        qDebug() << "Angles pour (110) : Psi = " + toString(psiCanA, 2) + "; " + toString(psiCanB, 2);
    }
}

void Dialog_canalisation::on_Rocking_clicked()
{
    int i = 0;
    int j = 0;
    int k = 0;
    int l = 0;
    // int m = 0;
    int intProgres = -1;
    int etapes = 0;
    int PHIdepart = angle.PHI;
    int THETAdepart = angle.THETA;
    int PSIdepart = angle.PSI;
    long spec[1024] = { };
    char typeIntegration;
    QStringList listeStat;

    g.amplitude = ui->lineEdit_amplitude->text().toDouble();
    g.pas = ui->lineEdit_pas->text().toDouble();
    g.min = ui->lineEdit_min->text().toInt();
    g.max = ui->lineEdit_max->text().toInt();
    g.fluence = ui->lineEdit_fluence->text().toDouble();
    if(ui->radioButtonCharge->isChecked()) g.type = 'I';
    else g.type = 'M';

    g.ymax = 10;

    if(g.amplitude>15)
    {
        QMessageBox::information(nullptr, "Amplitude trop grande", "Déplacement impossible");
        return;
    }

    DialogRockingConfirmation dlgR(repertoire);
    dlgR.setWindowTitle("Rocking curve");

    if(dlgR.exec())
    {
        QString temp;
        dlgR.GetOptions(rockPhi, rockTheta, rockPsi, temp);

        if(rockPhi && rockTheta) typeRocking = "Phi-Theta";
        else
        {
            if(rockPhi) typeRocking = "Phi";
            if(rockTheta) typeRocking = "Theta";
            if(rockPsi) typeRocking = "Psi";
        }

        repertoire = temp;
    }
    else return;

    if(g.courriel!="") ui->editCourriel->setText(g.courriel);
    ui->lineEdit_amplitude->setText(toString(g.amplitude, 2));
    ui->lineEdit_pas->setText(toString(g.pas, 2));
    ui->lineEdit_min->setText(QString::number(g.min));
    ui->lineEdit_max->setText(QString::number(g.max));
    ui->lineEdit_fluence->setText(toString(g.fluence, 2));
    if(g.type=='I') ui->radioButtonCharge->setChecked(true);
    else ui->radioButtonTemps->setChecked(true);

    amplitudeInt = qRound(g.amplitude*100.0);
    pasInt = qRound(g.pas*100.0);
    amplitudePhi = g.amplitude;
    amplitudeTheta = g.amplitude;
    amplitudePsi = g.amplitude;
    amplitudePhiInt = qRound(amplitudePhi*100.0);
    amplitudeThetaInt = qRound(amplitudeTheta*100.0);
    amplitudePsiInt = qRound(amplitudePsi*100.0);

    if(!verifier(amplitudeInt, pasInt)) return;

    if(typeRocking=="Phi-Theta")
    {
        amplitudePsiInt = 0;
        amplitudePsi = 0.0;
    }
    else
    {
        if(typeRocking=="Phi")
        {
            amplitudeThetaInt = 0;
            amplitudeTheta = 0.0;
            amplitudePsiInt = 0;
            amplitudePsi =0.0;
        }
        if(typeRocking=="Theta")
        {
            amplitudePhiInt = 0;
            amplitudePhi =0.0;
            amplitudePsiInt = 0;
            amplitudePsi =0.0;
        }
        if(typeRocking=="Psi")
        {
            amplitudeThetaInt = 0;
            amplitudeTheta = 0.0;
            amplitudePhiInt = 0;
            amplitudePhi =0.0;
        }
    }

    qDebug() << "Rocking curve";
    qDebug() << "g.min = "+QString::number(g.min);
    qDebug() << "g.max = "+QString::number(g.max);
    qDebug() << "typeRocking = "+typeRocking;

    if(ui->radioButtonCharge->isChecked())
    {
        ui->labelDecompte->setText("Charge");
        typeIntegration = 'I';
        fluenceInt = g.fluence/1000.0;
    }
    else
    {
        ui->labelDecompte->setText("Secondes");
        typeIntegration = 'M';
        fluenceInt = g.fluence;
    }

    barreProgres progress(this);
    progress.setLabelText("Heure de départ : "+QTime::currentTime().toString("hh:mm:ss"));
    progress.setWindowTitle("Progression");
    etapes = (2*amplitudeThetaInt/pasInt+1)*(2*amplitudePhiInt/pasInt+1)*(2*amplitudePsiInt/pasInt+1);
    progress.setRange(0, etapes);
    progress.setMinimumDuration(0);

    axisX->setLabelFormat("%.1f");
    g.xmin = -g.amplitude;
    g.xmax = g.amplitude;

    chartView->chart()->axes(Qt::Horizontal).first()->setRange(-g.amplitude, g.amplitude);
    chartView->chart()->axes(Qt::Vertical).first()->setRange(0,g.ymax);
    if(rockTheta) chartView->chart()->axes(Qt::Horizontal).first()->setTitleText("Thêta (Degrés)");
    if(rockPhi) chartView->chart()->axes(Qt::Horizontal).first()->setTitleText("Phi (Degrés)");
    if(rockPsi) chartView->chart()->axes(Qt::Horizontal).first()->setTitleText("Psi (Degrés)");
    chartView->chart()->axes(Qt::Vertical).first()->setTitleText("Comptes intégrés");

    QFile logFile("c:/MoteursQt/logs/log.txt");
    bool ok = logFile.open(QIODevice::WriteOnly);
    if(!ok)
    {
        QMessageBox msgBox;
        msgBox.setText("Impossible d'ouvrir ""log.txt"".");
        msgBox.exec();
    }


    MCB->stop();

    if(amplitudeThetaInt!=0)
        ard->deplace(toString(-g.amplitude, 2), "T");  // position THETA de départ
    if(amplitudePsiInt!=0)
        ard->deplace(toString(-g.amplitude, 2), "P");  // position PSI de départ

    chartView->chart()->removeAllSeries();
    connect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(updateGraphique(char,QString)));

    series = new QLineSeries();
    chartView->chart()->addSeries(series);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
    comptesCan = 1;

    for(l=-amplitudeThetaInt; l<=amplitudeThetaInt; l+=pasInt)
    {
        intProgres++;
        progress.setValue(intProgres);
        intProgres--;
        if(amplitudePhiInt!=0) ard->deplace(toString(-g.amplitude, 2), "C");  // position PHI de départ
        if(typeRocking=="Phi-Theta")
        {
            series = new QLineSeries();
            chartView->chart()->addSeries(series);
            series->attachAxis(axisX);
            series->attachAxis(axisY);
            series->clear();
        }

        comptesCan = 1;

        for (i=-amplitudePhiInt; i<=amplitudePhiInt; i+=pasInt)
        {
            intProgres++;
            progress.setValue(intProgres);
            intProgres--;
            for(int q=-amplitudePsiInt; q<=amplitudePsiInt; q+=pasInt)
            {
                intProgres++;
                progress.setValue(intProgres);

                comptesCanalisation[comptesCan] = 0;

                QString nomFichier = "rockingP"+QString::number(i)+"T"+QString::number(l)+".dat";
                if(typeRocking=="Psi") nomFichier = "RockingPsi"+QString::number(q)+".dat";

                MCB->clear();
                MCB->start();

                ard->integre(typeIntegration, fluenceInt);

                MCB->stop();
                logFile.write("readSpec");
                listeStat = MCB->spec(spec);

                QFile *spectre = new QFile(repertoire+"/"+nomFichier);

                if(spectre->open(QIODevice::WriteOnly)) {};

                if(spectre->isOpen())
                {
                    spectre->write("%% Charge mesurée = "+QString::number(g.chargeMesuree.toDouble()/g.facteurCharge).toLatin1()+" µC\n");
                    spectre->write("%% Live time = "+listeStat.at(0).toLatin1()+"\n");
                    spectre->write("%% Real time = "+listeStat.at(1).toLatin1()+"\n");
                    spectre->write("%% Phi = "+QString::number(i/100.0, 'f', 2).toLatin1()+"°\n");
                    spectre->write("%% Theta = "+QString::number(l/100.0, 'f', 2).toLatin1()+"°\n");
                    spectre->write("%% Psi = "+QString::number(angle.PSI/100.0, 'f', 2).toLatin1()+"°\n\n");
                    for(k=0; k<=1023; k++)
                    {
                        spectre->write(QString::number(spec[k]).toLatin1()+" "+"\n");
                    }
                    spectre->close();
                }
                else
                {
                    QMessageBox::information(nullptr, repertoire+"/rockingP", spectre->errorString());
                }

                for(j=g.min; j<=g.max; j++)
                {
                    comptesCanalisation[comptesCan] += spec[j];
                }

                if(typeRocking=="Theta") series->append(l/100.0, comptesCanalisation[comptesCan]);
                if(typeRocking=="Phi" || typeRocking=="Phi-Theta") series->append(i/100.0, comptesCanalisation[comptesCan]);
                if(typeRocking=="Psi") series->append(q/100.0, comptesCanalisation[comptesCan]);
                QApplication::processEvents();

                if(comptesCanalisation[comptesCan]>g.ymax)
                {
                    g.ymax = comptesCanalisation[comptesCan];
                    axisY->setRange(0, g.ymax*1.05);
                }

                comptesCan++;
                chartView->chart()->update();
                chartView->updateScene(QList<QRectF>{chartView->rect()});

                if(i!=amplitudePhiInt && amplitudePhiInt!=0) ard->deplace(QString::number(g.pas), "C");
                if(q!=amplitudePsiInt && amplitudePsiInt!=0) ard->deplace(QString::number(g.pas), "P");

                QApplication::processEvents();
                if (progress.wasCanceled()) {
                    ard->deplace(QString::number((PHIdepart-angle.PHI)/100.0), "C");
                    ard->deplace(QString::number((THETAdepart-angle.THETA)/100.0), "T");
                    ard->deplace(QString::number((PSIdepart-angle.PSI)/100.0), "P");
                    logFile.close();
                    return;
                }
            }

            if (progress.wasCanceled()) {
                ard->deplace(QString::number((PHIdepart-angle.PHI)/100.0), "C");
                ard->deplace(QString::number((THETAdepart-angle.THETA)/100.0), "T");
                ard->deplace(QString::number((PSIdepart-angle.PSI)/100.0), "P");
                logFile.close();
                return;
            }
        }
        if (progress.wasCanceled()) {
            ard->deplace(QString::number((PHIdepart-angle.PHI)/100.0), "C");
            ard->deplace(QString::number((THETAdepart-angle.THETA)/100.0), "T");
            ard->deplace(QString::number((PSIdepart-angle.PSI)/100.0), "P");
            logFile.close();
            return;
        }
        // m++;

        if(typeRocking=="Phi-Theta") WriteRockingCurve(repertoire+"/scanT"+QString::number(l)+".txt");

        ard->deplace(toString((PHIdepart-angle.PHI)/100.0, 2), "C");  // ramène PHI à zéro

        if(l != amplitudeThetaInt)
        {
            ard->deplace(toString(g.pas, 2), "T");
        }
    }

    if(typeRocking!="Phi-Theta") WriteRockingCurve(repertoire+"/scan.txt");

    disconnect(ard, SIGNAL(valeurIntegration(char, QString)), this, SLOT(updateGraphique(char, QString)));

    g.courriel = ui->editCourriel->text();
    if(g.courriel!="")
    {
        files.clear();
        arguments.clear();

        zip = new QProcess(parent);

        arguments << "d" << "c:/MoteursQt/données.zip" << "*" << "-r";
        zip->start("C:/Program Files/7-Zip/7z.exe", arguments);
        zip->waitForFinished();

        arguments.clear();
        arguments << "a" << "c:/MoteursQt/data/"+QDir(repertoire).dirName()+".zip" << repertoire;
        zip->start("C:/Program Files/7-Zip/7z.exe", arguments);
        zip->waitForFinished();

        QPixmap p = ui->graphicsView->grab();
        QOpenGLWidget *glWidget  = ui->graphicsView->findChild<QOpenGLWidget*>();
        if(glWidget){
            QPainter painter(&p);
            QPoint d = glWidget->mapToGlobal(QPoint())-ui->graphicsView->mapToGlobal(QPoint());
            painter.setCompositionMode(QPainter::CompositionMode_SourceAtop);
            painter.drawImage(d, glWidget->grabFramebuffer());
            painter.end();
        }
        p.save("c:/MoteursQt/graphique.png", "PNG");

        files.append("c:/MoteursQt/graphique.png");
        files.append("c:/MoteursQt/data/"+QDir(repertoire).dirName()+".zip");
        Smtp* smtp = new Smtp("Tandetron.RBS@gmail.com", g.mdpGoogle, "smtp.gmail.com", 465);
        smtp->sendMail("Tandetron.RBS@gmail.com", g.courriel, "Balayage terminé", "Balayage terminé", files);
    }

    ard->deplace(toString((THETAdepart-angle.THETA)/100.0, 2), "T");  // ramène THETA à zéro
    ard->deplace(toString((PSIdepart-angle.PSI)/100.0, 2), "P");

    logFile.close();
}

void Dialog_canalisation::WriteRockingCurve(QString fichierRocking)
{
    int i=0;
    int j=1;

    QFile fileRocking(fichierRocking);

    if(!fileRocking.open(QIODevice::WriteOnly)) {
        QMessageBox::information(nullptr, fichierRocking, fileRocking.errorString());
    }
    else {
        for (i=-amplitudeInt; i<=amplitudeInt; i+=pasInt)
        {
            fileRocking.write(QString::number(i).toLatin1()+"\t"
                                   +QString::number(comptesCanalisation[j]).toLatin1()+"\n");
            j++;
        }
    }

    fileRocking.close();

    return;
}

void Dialog_canalisation::closeEvent(QCloseEvent *event)
{
    g.positionFenetreCanalisation.setX(this->pos().x());
    g.positionFenetreCanalisation.setY(this->pos().y());
    g.fluence = ui->lineEdit_fluence->text().toDouble();
    g.amplitude = ui->lineEdit_amplitude->text().toDouble();
    g.pas = ui->lineEdit_pas->text().toDouble();
    g.min = ui->lineEdit_min->text().toInt();
    g.max = ui->lineEdit_max->text().toInt();
    effacerPics();
    event->accept();
}

bool verifier(int amplitude, int pas)
{
    if(amplitude % pas == 0) return true;
    else
    {
        QMessageBox::information(nullptr, "pas", "L'amplitude doit être un multiple du pas");
        return false;
    }
}

void Dialog_canalisation::updateCanAngles()
{
    ui->labelPhi->setText(toString(angle.PHI/100.0, 2)+"°");
    ui->labelTheta->setText(toString(angle.THETA/100.0, 2)+"°");
    ui->labelPsi->setText(toString(angle.PSI/100.0, 2)+"°");
}

void Dialog_canalisation::readSpec(char typeIntegration, double fluenceIntegration)
{
    qDebug() << "canalisation: readSpec";

    long specTemp[1024] = { };

    MCB->clear();
    MCB->start();
    connect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(updateGraphique(char,QString)));
    ard->integre(typeIntegration, fluenceIntegration);
    disconnect(ard, SIGNAL(valeurIntegration(char,QString)), this, SLOT(updateGraphique(char,QString)));

    qDebug() << "canalisation: intégration terminée";
    MCB->stop();
    MCB->spec(specTemp);
    for(int k=0; k<1024; k++) matriceSpectre[comptesCan][k] = specTemp[k];

    comptesCanalisation[comptesCan] = 0;
    for(int j=g.min; j<=g.max; j++)
    {
        comptesCanalisation[comptesCan] += specTemp[j];
    }

    series->append(comptesCan, comptesCanalisation[comptesCan]);

    if(comptesCanalisation[comptesCan]>g.ymax)
    {
        g.ymax = comptesCanalisation[comptesCan]*1.05;
        chartView->chart()->axes(Qt::Vertical).first()->setRange(g.ymin, g.ymax);
    }

    comptesCan++;
}

void Dialog_canalisation::positionSouris(const QPointF &point, bool)
{
    if(point.x()<axisX->max() && point.x()>=axisX->min() && point.y()<=axisY->max() && point.y()>=axisY->min())
    {
        double max = axisX->max();
        double phi = 0;
        double theta = 0;

        if(point.x()<=max/4.0)
        {
            phi = point.x()*g.pas-g.amplitude;
            theta = -g.amplitude;
        }
        if(point.x()>max/4.0 && point.x()<=max/2.0)
        {
            phi = g.amplitude;
            theta = (point.x()-max/4.0)*g.pas-g.amplitude;
        }
        if(point.x()>max/2.0 && point.x()<=3*max/4.0)
        {
            phi = -(point.x()-max/2.0)*g.pas+g.amplitude;
            theta = g.amplitude;
        }
        if(point.x()>3*max/4.0)
        {
            phi = -g.amplitude;
            theta = -(point.x()-3*max/4.0)*g.pas+g.amplitude;
        }

        if(typeRocking=="Canalisation")
            ui->labelPosX->setText("Phi: "+QString::number(phi, 'f', 1)+
                                   "<br>Theta: "+QString::number(theta, 'f', 1)+"<br>Comptes: "
                                  +QString::number(series->at(static_cast<int>(point.x())).y()));
        else
            ui->labelPosX->setText("Angle: "+QString::number(point.x(), 'f', 1)+"<br>Comptes: "
                                  +QString::number(series->at(static_cast<int>(point.x())).y()));
    }
    else ui->labelPosX->setText("");
}

void Dialog_canalisation::canStop()
{
    QMessageBox::StandardButton msg;

    msg = QMessageBox::question(this, "Canalisation",
                                "Interrompre le balayage ?",
                                QMessageBox::Yes|QMessageBox::No, QMessageBox::No);

    if(msg == QMessageBox::Yes)
    {
        canalisationStop = true;
        ard->stop();
    }
    else canalisationStop = false;
}

void Dialog_canalisation::rechargerMesure()
{
    QString nomFichier = QFileDialog::getOpenFileName(this, "Fichier de canalisation", "C:/MoteursQt","*.dat;;*.*");
    QFile mesure(nomFichier);
    QStringList listeDonnees;
    QString temp;
    int i, j = 0;

    plan = 0;
    effacerPics();

    if(mesure.open(QIODevice::ReadOnly))
    {
        listeDonnees = QString(mesure.readAll()).split('\n');
        mesure.close();
        comptesCan = listeDonnees.count()-5;
    }
    else return;

    if(listeDonnees.at(0).simplified() != "[Canalisation]" && listeDonnees.at(0).simplified() != "[Matrice]") return;

    g.xmax = comptesCan;
    g.ymax = 1;
    g.ymin = 1000000.0;
    unsigned long ymintemp = 0;
    unsigned long ymaxtemp = 0;

    chartView->chart()->removeAllSeries();
    series = new QLineSeries();
    chartView->chart()->addSeries(series);
    series->attachAxis(axisX);
    series->attachAxis(axisY);

    g.amplitude = listeDonnees.at(1).simplified().toDouble();
    g.pas = listeDonnees.at(2).simplified().toDouble();

    if(listeDonnees.at(0).simplified() == "[Canalisation]")
    {
        for(i=0; i<=comptesCan; i++)
        {
            ymaxtemp = ymintemp = listeDonnees.at(i+3).simplified().toUInt();
            series->append(i, ymaxtemp);
            comptesCanalisation[i] = ymaxtemp;
            if(ymaxtemp>g.ymax) g.ymax = static_cast<double>(ymaxtemp);
            if(ymintemp<g.ymin) g.ymin = static_cast<double>(ymintemp);
        }
    }
    else
    {
        QStringList canaux;
        for(i=0; i<=comptesCan; i++)
        {
            canaux = QString(listeDonnees.at(i+3)).split(" ");
            for(j=0;j<1023;j++) matriceSpectre[i][j] = canaux.at(j).toInt();
         }
        for(i=0; i<=comptesCan; i++)
        {
            comptesCanalisation[i] = 0;
            for(j=100; j<=200; j++) comptesCanalisation[i] += matriceSpectre[i][j];
            series->append(i, comptesCanalisation[i]);
            ymaxtemp = ymintemp = comptesCanalisation[i];
            if(ymaxtemp>g.ymax) g.ymax = static_cast<double>(ymaxtemp);
            if(ymintemp<g.ymin) g.ymin = static_cast<double>(ymintemp);
        }
    }

    axisX->setRange(0, comptesCan);
    axisY->setRange(g.ymin*0.95, g.ymax*1.05);

    chartCanalisationView->chart()->axes(Qt::Horizontal).first()->setRange(-g.amplitude, g.amplitude);
    chartCanalisationView->chart()->axes(Qt::Vertical).first()->setRange(-g.amplitude, g.amplitude);

    mesureCanalisation = true;
    typeRocking = "Canalisation";
}

void Dialog_canalisation::enregistrerMesure()
{
    QString nomFichier = QFileDialog::getSaveFileName(this, "Fichier de canalisation", nullptr,"*.dat;;*.*");
    QFile mesure(nomFichier);

    if(!mesure.open(QIODevice::WriteOnly)) return;

    WriteCanalisation(nomFichier);
}

void myChartView::dezoomer()
{
    chart()->axes().at(1)->setRange(g.ymin*.95, g.ymax*1.05);
    chart()->axes().at(0)->setRange(0, qRound(8*g.amplitude/g.pas));
}

void myChartView::dezoomerAjuste()
{
    axisX->setRange(0, g.xmax);
    axisY->setRange(g.ymin*0.95, g.ymax*1.05);
}

void Dialog_canalisation::setCourriel(QString courriel)
{
    ui->editCourriel->setText(courriel);
    g.courriel = courriel;
}

bool Dialog_canalisation::ifCanalisationStop()
{
    MCB->stop();

    g.monitorerCourant = false;

    ard->deplace(toString(((phiInit-angle.PHI)/100.0),2), "C");
    ard->deplace(toString(((thetaInit-angle.THETA)/100.0),2), "T");
    ard->deplace(toString(((psiInit-angle.PSI)/100.0),2), "P");

    WriteCanalisation();

    ui->boutonGo->setText("");
    ui->boutonGo->setIcon(QIcon(":/images/balayage"));
    disconnect(ui->boutonGo, SIGNAL(clicked()), this, SLOT(canStop()));
    connect(ui->boutonGo, SIGNAL(clicked()), this, SLOT(on_boutonGo_clicked()));
    canalisationStop = false;
    ui->boutonCanalisation->setDisabled(false);
    ui->Rocking->setDisabled(false);

    return true;
}

void Dialog_canalisation::changerMarges()
{
    dialog_marges dlg(this);

    dlg.exec();

    axisX->setRange(g.xmin, g.xmax);
    axisY->setRange(g.ymin, g.ymax);
}

void Dialog_canalisation::on_editCourriel_editingFinished()
{
    emit adresseChangee(ui->editCourriel->text());
}

void Dialog_canalisation::smooth()
{
    QLineSeries temp;
    int nbComptes = series->count()-1;

    temp.append(0, (series->at(0).y()+series->at(1).y()+series->at(2).y()+series->at(nbComptes).y()+
                 series->at(nbComptes-1).y())/5);
    temp.append(1, (series->at(1).y()+series->at(2).y()+series->at(3).y()+series->at(nbComptes).y()+
                 series->at(0).y())/5);
    for(int i=2; i<=nbComptes-2; i++)
    {
        temp.append(i, (series->at(i-2).y()+series->at(i-1).y()+series->at(i).y()+series->at(i+1).y()
                        +series->at(i+2).y())/5);
    }
    temp.append(nbComptes-1, (series->at(nbComptes-3).y()+series->at(nbComptes-2).y()+
                 series->at(nbComptes-1).y()+series->at(nbComptes).y()+series->at(0).y())/5);
    temp.append(nbComptes, (series->at(nbComptes-2).y()+series->at(nbComptes-1).y()+
                 series->at(nbComptes).y()+series->at(0).y()+series->at(1).y())/5);

    chartView->chart()->removeAllSeries();
    series = new QLineSeries();
    for(int i=0; i<=nbComptes; i++) series->append(temp.at(i));
    chartView->chart()->addSeries(series);
    series->attachAxis(axisX);
    series->attachAxis(axisY);
    chart->update();
}

void Dialog_canalisation::changerBornesCanalisation()
{
    Dialog_matriceCanalisation dlg(this);

    dlg.exec();

    g.ymax = 10.0;
    g.ymin = 1000000.0;
    chart->removeAllSeries();
    series = new QLineSeries();
    chart->addSeries(series);
    series->attachAxis(axisX);
    series->attachAxis(axisY);

    for(int i=0; i<comptesCan; i++)
    {
        comptesCanalisation[i] = 0;
        for(int j=g.canalMin; j<=g.canalMax; j++)
        {
            comptesCanalisation[i] += matriceSpectre[i][j];
        }

        series->append(i, comptesCanalisation[i]);

        if(comptesCanalisation[i]>g.ymax) g.ymax = comptesCanalisation[i]*1.01;
        if(comptesCanalisation[i]<g.ymin) g.ymin = comptesCanalisation[i]*0.99;
    }
    chartView->chart()->axes(Qt::Vertical).first()->setRange(g.ymin, g.ymax);
}

void myChartView::removeFits()
{
    while(chart()->series().count()>1) chart()->removeSeries(chart()->series().last());
}

void Dialog_canalisation::enlevePoint()
{
    if(plan<1) return;

    plan--;

    if(chartView->picFitte[plan]==true)
        chartView->chart()->removeSeries(chartView->chart()->series().last());

    chartView->picFitte[plan] = false;

    switch ( plan )
    {
    case 0:
    case 1:
        plan1->remove(plan);
        break;
    case 2:
    case 3:
        plan2->remove(plan-2);
        break;
    case 4:
    case 5:
        plan3->remove(plan-4);
        break;
    case 6:
    case 7:
        plan4->remove(plan-6);
        break;
    }

    chartView->pointsCanaux[nombreCanaux] = 0;
    nombreCanaux--;
    chartView->chart()->update();
}
