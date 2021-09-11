#include "settingsdialog.h"
#include "./ui_settingsdialog.h"
#include "mainwindow.h"

settingsDialog::settingsDialog(QWidget *parent) :
    QDialog(parent)
  , ui(new Ui::settingsDialog)
{
    ui->setupUi(this);
    ui->enableStop->setChecked(loadsettings("enablestop").toBool());
    ui->pumpdetector->setChecked(loadsettings("pumpdetector").toBool());
    ui->banreload->setValue(loadsettings("banreload").toInt());
    if (ui->banreload->value() == 0) ui->banreload->setValue(4);
    ui->low_high->setValue(loadsettings("low_high").toInt());
    if (ui->low_high->value() == 0) ui->low_high->setValue(25);
    ui->timer_min->setValue(loadsettings("timer_min").toInt());
    if (ui->timer_min->value() == 0) ui->timer_min->setValue(15);
    ui->lookbackcandles->setValue(loadsettings("lookbackcandles").toInt());
    if (ui->lookbackcandles->value() == 0) ui->lookbackcandles->setValue(10);
    ui->candles_10->setValue(loadsettings("candles_10").toInt());
    if (ui->candles_10->value() == 0) ui->candles_10->setValue(12);
    ui->rsi_stop_nr->setValue(loadsettings("rsi_stop_nr").toInt());
    ui->apikey->setText(loadsettings("apikey").toString());
    ui->autostopbuyrestart->setChecked(loadsettings("autorestart").toBool());
    ui->servers_2->setText(loadsettings("autoserversrestart").toString());
    ui->redcandles_2->setValue(loadsettings("redcandles").toDouble());
    if (ui->redcandles_2->value() == 0) ui->redcandles_2->setValue(3);
    ui->persentgreen->setValue(loadsettings("greencandles").toDouble());
    if (ui->persentgreen->value() == 0) ui->persentgreen->setValue(3);
    QStringList timeframes=loadsettings("timeframes").toStringList();
    if (timeframes.isEmpty()) timeframes={"5m","1h","2h","4h","8h"};

    for(auto & t : timeframes) ui->timeframe->addItem(t);
    ui->timeframe->setCurrentText(loadsettings("timeframe").toString());
    QStringList servers=loadsettings("servers").toStringList();
    for(auto & a : servers) ui->servers->append(a);
}

     /*How many BTC candles red since last loss to stopbot==that hvere last bot loss+redcandles happend on current candle autocalc in now with close.
        percent of timeframe elapset after stopbot to determent if green or red if green after time of hour and redcandles==elapset=lastredcandles

        if (price open < close && times = lasttime )*/

settingsDialog::~settingsDialog()
{
    delete ui;
}

QVariant settingsDialog::loadsettings(QString settings)
{
    QVariant returnvar;
    QSettings appsettings("QTinman",appgroup);
    appsettings.beginGroup(appgroup);
    returnvar = appsettings.value(settings);
    appsettings.endGroup();
    return returnvar;
}

void settingsDialog::savesettings(QString settings, QVariant attr)
{
    QSettings appsettings("QTinman",appgroup);
    appsettings.beginGroup(appgroup);
    appsettings.setValue(settings,QVariant::fromValue(attr));
    appsettings.endGroup();
}

void settingsDialog::on_buttonBox_accepted()
{
    savesettings("timeframe",ui->timeframe->currentText());
    savesettings("autorestart",ui->autostopbuyrestart->isChecked());
    savesettings("redcandles",ui->redcandles_2->value());
    savesettings("greencandles",ui->persentgreen->value());
    savesettings("autoserversrestart",ui->servers_2->text());
    savesettings("enablestop",ui->enableStop->isChecked());
    savesettings("pumpdetector",ui->pumpdetector->isChecked());
    savesettings("banreload",ui->banreload->value());
    savesettings("rsi_stop_nr",ui->rsi_stop_nr->value());
    savesettings("low_high",ui->low_high->value());
    savesettings("candles_10",ui->candles_10->value());
    savesettings("timer_min",ui->timer_min->value());
    savesettings("apikey",ui->apikey->text());
    savesettings("lookbackcandles",ui->lookbackcandles->value());
    QStringList servers=ui->servers->toPlainText().split("\n");
    QSettings appsettings("QTinman",appgroup);
    appsettings.beginGroup(appgroup);
    appsettings.setValue("servers", QVariant::fromValue(servers));
    appsettings.endGroup();
}

void settingsDialog::on_autofillservers_triggered(QAction *arg1)
{
    QStringList servers=loadsettings("servers").toStringList();
    for(auto & a : servers) ui->servers_2->setText(a+",");
}

void settingsDialog::on_autofillservers_clicked()
{
    QStringList servers=loadsettings("servers").toStringList();
    for(auto & a : servers) ui->servers_2->setText(a+",");
}
