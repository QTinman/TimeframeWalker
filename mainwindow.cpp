#include "mainwindow.h"
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QtCore>
#include "./ui_mainwindow.h"
#include <QAction>

QString appgroup="buysellmonitor";
QString filename="candledata.json",pair="BTCUSDT",timeframe="1h",botcommand="", blacklistdisplay="";

long startdate;
QDateTime lastban=QDateTime::currentDateTime();
int limit=24,days=24, commandid=0,  tot_average_percent, tot_downturn, tot_pair_whitelist;
double tot_movepr=0;
QTimer *timer;
QStringList timeframes={"5m","1h","2h","4h","8h","1d"}, blacklist, permblacklist, serverlist, botwhitelist, stakelist;
//={"ROSE/USDT","ROSE/BUSD","SOL/BUSD","SRM/BUSD","CRV/BUSD","ATOM/BUSD","CRV/USDT","ATOM/USDT"};
bool customtimeframe=false, stopbot=false, botstopped=false, servererror=false, today=false, timeron=true, searchon=false, firstrun=true, isblacklist=false;

QStringList pairlist = {"1INCHUSDT","AAVEUSDT","ADAUSDT","ALGOUSDT","ALICEUSDT","ALPHAUSDT","ANKRUSDT","ANTUSDT","ARUSDT","ARDRUSDT","ATOMUSDT",
                        "AVAXUSDT","AXSUSDT","BAKEUSDT","BALUSDT","BANDUSDT","BATUSDT","BCHUSDT","BNTUSDT","BTCUSDT","BTCSTUSDT","BTGUSDT","BTSUSDT","BTTUSDT",
                        "CAKEUSDT","CELOUSDT","CELRUSDT","CFXUSDT","CHZUSDT","CKBUSDT","COMPUSDT","COTIUSDT","CRVUSDT","CTSIUSDT","CVCUSDT",
                        "DASHUSDT","DATAUSDT","DCRUSDT","DENTUSDT","DGBUSDT","DODOUSDT","DOGEUSDT","DOTUSDT","EGLDUSDT","ENJUSDT","EOSUSDT",
                        "ETCUSDT","ETHUSDT","FETUSDT","FILUSDT","FTMUSDT","FTTUSDT","FUNUSDT","GRTUSDT","HBARUSDT","HIVEUSDT","HNTUSDT","HOTUSDT",
                        "ICPUSDT","ICXUSDT","INJUSDT","IOSTUSDT","IOTXUSDT","JSTUSDT","KAVAUSDT","KMDUSDT","KNCUSDT","KSMUSDT","LINKUSDT","LPTUSDT",
                        "LRCUSDT","LSKUSDT","LTCUSDT","LUNAUSDT","MANAUSDT","MATICUSDT","MDXUSDT","MKRUSDT","MTLUSDT","NANOUSDT","NEARUSDT",
                        "NEOUSDT","NKNUSDT","NMRUSDT","NUUSDT","OCEANUSDT","OGNUSDT","OMGUSDT","ONEUSDT","ONGUSDT","ONTUSDT","OXTUSDT","PAXUSDT",
                        "QTUMUSDT","REEFUSDT","RENUSDT","REPUSDT","RIFUSDT","RLCUSDT","RSRUSDT","RUNEUSDT","RVNUSDT","SANDUSDT","SCUSDT","SHIBUSDT",
                        "SKLUSDT","SNXUSDT","SOLUSDT","SRMUSDT","STMXUSDT","STORJUSDT","STRAXUSDT","STXUSDT","SUNUSDT","SUPERUSDT","SUSHIUSDT",
                        "SXPUSDT","TFUELUSDT","THETAUSDT","TKOUSDT","TRXUSDT","UMAUSDT","UNIUSDT","VETUSDT","VTHOUSDT","WAVESUSDT","WINUSDT",
                        "WRXUSDT","XEMUSDT","XLMUSDT","XMRUSDT","XRPUSDT","XTZUSDT","XVGUSDT","XVSUSDT","YFIUSDT","ZECUSDT","ZENUSDT","ZILUSDT",
                        "ZRXUSDT"};


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    QDateTime cdt=QDateTime::currentDateTime().addDays(-1);
    this->setWindowTitle("Timeframe Walker");
    setGeometry(loadsettings("position").toRect());
    manager = new QNetworkAccessManager(this);
    connect(manager, SIGNAL(finished(QNetworkReply*)), this, SLOT(replyFinished(QNetworkReply*)));
    ui->pairlist->addItems(pairlist);
    ui->pairlist->setCurrentText(pair);
    ui->timeframes->addItems(timeframes);
    ui->timeframes->setCurrentText(timeframe);
    lastban = loadsettings("lastban").toDateTime();
    isblacklist = loadsettings("isblacklist").toBool();
    blacklistdisplay = loadsettings("activeblacklist").toString();
    botwhitelist=loadsettings("whitelist").toStringList();
    int timer_min = loadsettings("timer_min").toInt();
    if (timer_min == 0) timer_min=15;
    ui->rsi->setValue(35);
    timer = new QTimer(this);
    if (!timer->isActive()) {
        connect(timer, SIGNAL(timeout()), this, SLOT(timerdone()));
        if (timeron) timer->start(timer_min*60000);
    }
    QDate cd = QDate::currentDate();
    serverlist=loadsettings("servers").toStringList();
    if (serverlist.length() == 0) ui->menubar->hide(); // hide menubar if no servers
    ui->startdate->setDate(cd.addDays(-1));
    connect(ui->reload, SIGNAL(clicked()), this,SLOT(reload_pressed()));
    startdate = cdt.currentMSecsSinceEpoch()-86400000;
    ui->message->setText("Forward date: "+ cd.toString("ddd d MMM yy"));
    ui->forwarddays->setValue(limit/days);
    pair=ui->pairlist->currentText();
    commandid=1;
    do_download();

}

MainWindow::~MainWindow()
{
    savesettings("position",this->geometry());
    savesettings("lastban",lastban);
    delete ui;
}

void MainWindow::do_download()  // Docs https://binance-docs.github.io/apidocs/spot/en/
{
    botcommand="";
    QUrl url = QUrl(QString("https://www.binance.com/api/v3/klines?symbol="+pair+"&interval="+timeframe+"&limit="+QString::number(limit))+"&startTime="+QString::number(startdate));
    QNetworkRequest request(url);
    manager->get(request);
}


QVariant MainWindow::loadsettings(QString settings)
{
    QVariant returnvar;
    QSettings appsettings("QTinman",appgroup);
    appsettings.beginGroup(appgroup);
    returnvar = appsettings.value(settings);
    appsettings.endGroup();
    return returnvar;
}

void MainWindow::savesettings(QString settings, QVariant attr)
{
    QSettings appsettings("QTinman",appgroup);
    appsettings.beginGroup(appgroup);
    appsettings.setValue(settings,QVariant::fromValue(attr));
    appsettings.endGroup();
}

QJsonDocument MainWindow::ReadJson(const QString &path)
{
    QFile file( path );
    QJsonArray jsonArray;
    QJsonDocument cryptolist;
    if( file.open( QIODevice::ReadOnly ) )
    {
        QByteArray bytes = file.readAll();
        file.close();

        QJsonParseError parserError;
        cryptolist = QJsonDocument::fromJson(bytes, &parserError);
        QJsonObject jsonObject = cryptolist.object();

    }
    return cryptolist;
}

bool MainWindow::readJsonFile(QString file_path, QVariantMap& result)
{
    // step 1
    QFile file_obj(file_path);
    if (!file_obj.open(QIODevice::ReadOnly)) {
    qDebug() << "Failed to open " << file_path << "\n";
    exit(1);
    }

    // step 2
    QTextStream file_text(&file_obj);
    QString json_string;
    json_string = file_text.readAll();
    file_obj.close();
    QByteArray json_bytes = json_string.toLocal8Bit();

    // step 3
    auto json_doc = QJsonDocument::fromJson(json_bytes);

    if (json_doc.isNull()) {
        qDebug() << "Failed to create JSON doc." << "\n";
        return false;
    }
    if (!json_doc.isObject()) {
        qDebug() << "JSON is not an object." << "\n";
        return false;
    }

    QJsonObject json_obj = json_doc.object();

    if (json_obj.isEmpty()) {
        qDebug() << "JSON object is empty." << "\n";
        return false;
    }

    // step 4
    result = json_obj.toVariantMap();
    return true;
}

double calc_rsi(QStringList rsi_list)
{
    int counter=0,samples=15;
    double avgGain=0,avgLoss=0,rsi=0;
    for (int i=1;i<samples;i++ ) {
        double value=rsi_list[i].toDouble();
        if (value>=0) avgGain+=value;
        else avgLoss+=value*-1;
        counter++;
    }
    avgGain/=counter;
    avgLoss/=counter;
    for (int i=counter+1;i<rsi_list.count();i++) {
        double value=rsi_list[i].toDouble();
        if (value>=0) {
            avgGain=(avgGain*(13)+value)/14;
            avgLoss=(avgLoss*(13))/14;
        } else {
            value*=-1;
            avgLoss=(avgLoss*(13)+value)/14;
            avgGain=(avgGain*(13))/14;
        }
    }
    double rs=avgGain/avgLoss;
    rsi=100-(100/(1+rs));
    return rsi;
}

QString addslashpair(QString pair)
{
    QString tmppair=pair.mid(0,pair.length()-4)+"/"+pair.mid(pair.length()-4,4);
    return tmppair;
}

void MainWindow::process_json()
{
    QStringList rsi_list;
    QJsonDocument jsonDoc = ReadJson(filename);
    double low,high,open,close,previous_close=0,previous_high=0;
    QDateTime dt;
    QTime ct=QTime::currentTime();
    stopbot=false;
    double lowprice=0,highprice=0,lowopen=0,highopen=0,lowclose=0,highclose=0, averageprice=0;
    QString QHigh_date, QLow_date,QOpen_low_date,QOpen_high_date,QClose_low_date,QClose_high_date;
    for (int i=0;i<limit;i++)
    {
        QString Qopen = jsonDoc[i][1].toString(); // 1=open
        QString Qhigh = jsonDoc[i][2].toString(); // 2=high
        QString Qlow = jsonDoc[i][3].toString(); // 3=low
        QString Qclose = jsonDoc[i][4].toString(); // 4=close
        if (i==0) rsi_list.append(QString::number(Qclose.toDouble()-Qopen.toDouble()));
        if (i>0) rsi_list.append(QString::number(Qclose.toDouble()-previous_close));
        low = Qlow.toDouble();
        high = Qhigh.toDouble();
        open = Qopen.toDouble();
        close = Qclose.toDouble();
        averageprice+=low+high;
        if (lowprice > low || lowprice == 0) {
            lowprice=low;
            double timestamp = jsonDoc[i][0].toDouble(); // open time
            dt.setMSecsSinceEpoch(timestamp);
            QLow_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (highprice < high) {
            highprice=high;
            double timestamp = jsonDoc[i][0].toDouble(); // open time
            dt.setMSecsSinceEpoch(timestamp);
            QHigh_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (lowopen > open || lowopen == 0) {
            lowopen=open;
            double timestamp = jsonDoc[i][0].toDouble(); // open time
            dt.setMSecsSinceEpoch(timestamp);
            QOpen_low_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (highopen < open) {
            highopen=open;
            double timestamp = jsonDoc[i][0].toDouble(); // open time
            dt.setMSecsSinceEpoch(timestamp);
            QOpen_high_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (lowclose > close || lowclose == 0) {
            lowclose=close;
            double timestamp = jsonDoc[i][6].toDouble(); // close time
            dt.setMSecsSinceEpoch(timestamp);
            QClose_low_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (highclose < close) {
            highclose=close;
            double timestamp = jsonDoc[i][6].toDouble(); // close time
            dt.setMSecsSinceEpoch(timestamp);
            QClose_high_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (pair=="BTCUSDT" && botMonitor(previous_high,high,previous_close,close, i)) {
            stopbot=true;
            qDebug() << previous_high << " " << high << " " << previous_close << " " << close << " " << i;
        }
        previous_high=Qhigh.toDouble();
        previous_close=Qclose.toDouble();
    }
    double rsi=0;
    if (limit==33) rsi = calc_rsi(rsi_list);
    if (limit == 33 && rsi < loadsettings("rsi_stop_nr").toInt() && loadsettings("enablestop").toBool() && pair == "BTCUSDT") stopbot=true;
    if (stopbot && !botstopped && loadsettings("enablestop").toBool()) {
        botstopped=true;
        qDebug() << rsi;
        for ( const auto& s : serverlist  )
            strat_command("stopbuy","","post",s);
        //if (searchon) strat_command("forcesell","{\"tradeid\": \"all\"}");
        ui->transferLog->appendPlainText("BotStopped!");
    }
    if (!stopbot && botstopped && loadsettings("enablestop").toBool()) {
        botstopped=false;
        for ( const auto& s : serverlist  )
            strat_command("reload_config","","post",s);
        ui->transferLog->appendPlainText("BotReloaded!");
    }
    averageprice = averageprice/limit/2;
    QDate cd = QDate::currentDate();
    int today=(QDateTime::currentDateTime().currentMSecsSinceEpoch()+startdate)/86400000;
    cd = cd.addDays(-(limit/days)-today);
    int trailingZeros=2;
    if (previous_close<0.001) trailingZeros=7;
    if (previous_close<0.1&&previous_close>0.001) trailingZeros=5;
    //qDebug() << trailingZeros << " " << previous_close;
    double percent_change=(highprice/lowprice*100)-100;
    if (!ui->seekAll->isChecked() && !searchon) {
        ui->transferLog->appendPlainText("Timeframe: "+timeframe+" - Number of candles: "+QString::number(limit));
        ui->transferLog->appendPlainText("Pair: "+pair+" Startdate: "+ui->startdate->date().toString("ddd d MMM"));
        //ui->transferLog->appendPlainText("--- Low ---");
        ui->transferLog->appendPlainText("Last close: "+QLocale(QLocale::English).toString(previous_close,'F',trailingZeros));
        ui->transferLog->appendPlainText("Lowest price: "+ QLocale(QLocale::English).toString(lowprice,'F',trailingZeros) + " Date: " + QLow_date);
        ui->transferLog->appendPlainText("Lowest open: "+ QLocale(QLocale::English).toString(lowopen,'F',trailingZeros) + " Date: " + QOpen_low_date);
        ui->transferLog->appendPlainText("Lowest close: "+ QLocale(QLocale::English).toString(lowclose,'F',trailingZeros) + " Date: " + QClose_low_date);
        //ui->transferLog->appendPlainText("--- High ---");
        ui->transferLog->appendPlainText("Average price: "+ QLocale(QLocale::English).toString(averageprice,'F',trailingZeros));
        if (limit==33) ui->transferLog->appendPlainText("RSI: "+ QLocale(QLocale::English).toString(rsi,'F',2));
        ui->transferLog->appendPlainText("Highest price: "+ QLocale(QLocale::English).toString(highprice,'F',trailingZeros) + " Date: " + QHigh_date);
        ui->transferLog->appendPlainText("Highest open: "+ QLocale(QLocale::English).toString(highopen,'F',trailingZeros) + " Date: " + QOpen_high_date);
        ui->transferLog->appendPlainText("Highest close: "+ QLocale(QLocale::English).toString(highclose,'F',trailingZeros) + " Date: " + QClose_high_date);

        ui->transferLog->appendPlainText("Percent change: "+ QLocale(QLocale::English).toString(percent_change,'F',2)+"%");
        ui->transferLog->appendPlainText("------------------------");
    } else {
        if (ui->rsi->value() >= rsi && loadsettings("enablestop").toBool() && !searchon) {
            ui->transferLog->appendPlainText(pair+" Last close "+QLocale(QLocale::English).toString(previous_close,'F',trailingZeros)+" RSI "+QLocale(QLocale::English).toString(rsi,'F',2));
        }
        if (searchon) {
            double percent_change_close=(highclose/lowclose*100)-100;
            int low_high=loadsettings("low_high").toInt();
            //if (percent_change_close > low_high) ui->transferLog->appendPlainText( pair + " rise " + QLocale(QLocale::English).toString(percent_change_close,'F',2)+"% RSI "+QLocale(QLocale::English).toString(rsi,'F',2)+" - " + ct.toString());
            //if (high/low > 1.25) qDebug() << pair << " " << QLocale(QLocale::English).toString(percent_change,'F',2)+"%" << " rise " << ct.toString();
        }
    }
    if (firstrun) {
        firstrun=false;
        timerdone();
    }
}



void MainWindow::replyFinished (QNetworkReply *reply)
{
    if(reply->error())
    {
        ui->transferLog->appendPlainText("ERROR!");
        ui->transferLog->appendPlainText(reply->errorString());
    }
    else
    {
        //ui->transferLog->appendPlainText(reply->header(QNetworkRequest::ContentTypeHeader).toString());
        //ui->transferLog->appendPlainText(reply->header(QNetworkRequest::LastModifiedHeader).toDateTime().toString());
        //ui->transferLog->appendPlainText(reply->header(QNetworkRequest::ContentLengthHeader).toString());
        //ui->transferLog->appendPlainText(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toString());
        //ui->transferLog->appendPlainText(reply->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toString());
        //ui->transferLog->appendPlainText("OK");

        QFile *file = new QFile(filename);
        if (file->error()) qDebug() << file->errorString();
        QByteArray data=reply->readAll();
        QJsonParseError parserError;
        QJsonDocument cryptolist = QJsonDocument::fromJson(data, &parserError);
        if(file->open(QFile::WriteOnly))
        {
            file->write(data);
            file->flush();
            file->close();
        }
        delete file;
        //qDebug() << commandid;
        QJsonDocument jsonDoc = ReadJson(filename);
        //qDebug() << jsonDoc[0]["trade_id"] << " " << jsonDoc.isArray() << " " << jsonDoc.array();
        /*if (commandid==3 && !jsonDoc.isEmpty()) {
            //qDebug() << jsonDoc.array().count();
            qDebug() << ispump(jsonDoc);
        }*/
        //qDebug() << commandid;
        if (commandid==5 && !jsonDoc.isEmpty()) ctrl_whitelist(jsonDoc["whitelist"]);
        if (commandid==6 && !jsonDoc.isEmpty()) {
            //qDebug() << pair;
            if (ispump(jsonDoc) && loadsettings("pumpdetector").toBool()) {
                QString tmppair=pair.mid(0,pair.length()-4)+"/"+pair.mid(pair.length()-4,4);
                blacklist.append(tmppair);
                if (!blacklistdisplay.contains(tmppair)) blacklistdisplay += tmppair + " ";
                savesettings("activeblacklist",blacklistdisplay);
            }
            commandid=5;
        }
        if (botcommand == "status" && !jsonDoc.isEmpty()) {
            for (int i=0;i<jsonDoc.array().count() ;i++ ) {
                ui->transferLog->appendPlainText(QString::number(jsonDoc[i]["trade_id"].toDouble()));
                ui->transferLog->appendPlainText(jsonDoc[i]["pair"].toString());
                int pos=jsonDoc[i]["pair"].toString().indexOf("/");
                pair=jsonDoc[i]["pair"].toString().mid(0,pos)+jsonDoc[i]["pair"].toString().mid(pos+1,jsonDoc[i]["pair"].toString().length()-pos);
                //qDebug() << pair;
                //qDebug() << "Array count " << jsonDoc.array().count();
                timeframe="1h";
                limit=33;
                startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(3600000*33);
                commandid=3;
                do_download();
            }
        }
        if (!jsonDoc["status"].toString().isEmpty()) ui->transferLog->appendPlainText(jsonDoc["status"].toString());
        if (botcommand.isEmpty()) process_json();
    }

    reply->deleteLater();
}

bool MainWindow::ispump(QJsonDocument jsonDoc)
{
    double firstclose,lastclose1, lastclose2, low=1000000,
            high=0, ten_minus=0, previous_movement=0, movement=0,previous_close=0,
            average_movement=0, max_movement=0, avrvol=0,lastvol=0,livevol=0,greencandle=0;
    int movementlogic=0, redcandles=0, downturn=0;
    QString qfirstclose,qlastclose1, qlastclose2, close, qten_minus, qvolumn;
    QStringList rsi_list;
    //delay(1000);
    QTime ct=QTime::currentTime();
    int lookback = loadsettings("lookbackcandles").toInt();
    for (int i=0;i<limit;i++)
    {
        qvolumn = jsonDoc[i][5].toString(); // 0=volumn
        if (i==0) qfirstclose = jsonDoc[i][4].toString(); // 4=close
        QString Qopen = jsonDoc[i][1].toString(); // 1=open
        if (i==limit-1) qlastclose1 = jsonDoc[i][4].toString(); // 4=close
        if (i==limit-2) qlastclose2 = jsonDoc[i][4].toString(); // 4=close
        if (i==limit-lookback) qten_minus = jsonDoc[i][4].toString(); // 4=close
        close = jsonDoc[i][4].toString();
        if (low > close.toDouble()) low = close.toDouble();
        if (high < close.toDouble()) high = close.toDouble();
        if (Qopen.toDouble()>close.toDouble()) redcandles++;  // red candle

        //if (i==0) qDebug() << pair << " fistvolumn " << qvolumn;
        //if (i==16) qDebug() << "middlevolumn " << qvolumn;
        //if (i==limit-2) qDebug() << "endvolumn " << qvolumn;
        if (i>limit-7 && i<limit-2) avrvol+=qvolumn.toDouble();
        if (i==limit-2) lastvol=qvolumn.toDouble();
        if (i==limit-1) livevol=qvolumn.toDouble();

        // detect start of a pump
        if (i==0) rsi_list.append(QString::number(close.toDouble()-Qopen.toDouble()));
        if (i>0) rsi_list.append(QString::number(close.toDouble()-previous_close));
        if (previous_close > 0) movement=(close.toDouble()/previous_close*100)-100;
        else movement=(close.toDouble()/Qopen.toDouble()*100)-100;

        greencandle+=movement;
        if (movement<-2.5 ) downturn--;
        if (movement>max_movement && i<limit-1) max_movement=movement;
        //qDebug() << average_movement << " " << movement;
        if (movement!=0 && i<limit-1) {
            //if (i<limit-8 && pair=="AXSUSDT") qDebug() << movement;
            if (movement > 0) {
                average_movement+=movement;
                movementlogic+=1;
            }
            else {
                average_movement-=movement;
                movementlogic-=1;
            }
        }
        //if (i==limit-1) qDebug() << average_movement << " " << movement;
        //if (i==limit-1 && previous_movement < movement-5) qDebug() << pair << " " << previous_movement << " " << movement << " " << close << " " << ct;
        previous_movement=movement;
        previous_close=close.toDouble();
    }
    //Calculation of variables
    avrvol=avrvol/5;
    average_movement=average_movement/(limit-1);
    //if (average_movement < 0.4) qDebug() << "Average movement " << pair << " " << average_movement;
    double rsi=calc_rsi(rsi_list);
    firstclose = qfirstclose.toDouble();
    lastclose1 = qlastclose1.toDouble();
    lastclose2 = qlastclose2.toDouble();
    double movepr=(lastclose1/lastclose2*100)-100;
    tot_movepr+=movepr;
    tot_pair_whitelist++;
    if (movepr > 0) {
        tot_movepr+=movepr;

    }
    else {
        tot_movepr-=movepr;

    }
    //qDebug() << pair << " " << movepr;
    ten_minus = qten_minus.toDouble();
    double rise=(high/low*100)-100;
    double low_high=loadsettings("low_high").toDouble()/100+1;
    double candles_10=loadsettings("candles_10").toDouble()/100+1;
    bool pumpdetector=loadsettings("pumpdetector").toBool();
    bool autorestart=loadsettings("autorestart").toBool();

    QTime ctime=QTime::currentTime();
    int minutes=ctime.minute();
    //a stopbuy logic

    tot_average_percent +=movementlogic;
    tot_downturn += downturn;
    if (reloadlogic(redcandles) && autorestart) qDebug() << "reload_pressed"; //reload_pressed();
    if (autorestart) stopbuylogic(greencandle,movementlogic,downturn);


    // a forcebuy if commands, a pump detector if commands
    if (avrvol*1.5<livevol && minutes < 40 && lastclose2<lastclose1) {
        qDebug() << pair << " average volume*1.55 < live"
    << QLocale(QLocale::English).toString(avrvol,'F',2) << " last full candle volume " << QLocale(QLocale::English).toString(lastvol,'F',2) << " live candle volume " <<
       QLocale(QLocale::English).toString(livevol,'F',2) << " close1 " << QLocale(QLocale::English).toString(lastclose1,'F',2) << " close2" <<
       QLocale(QLocale::English).toString(lastclose2,'F',2);
       //forcebuy(addslashpair(pair),0,"192.168.3.10:8020");
    }
    //if (average_movement<0.1) qDebug() << "Slow movement coin " << pair;
    //if (average_movement+0.5 < movement && average_movement+2 > movement && high/low < 1.10) qDebug() << "Average Movementdetect " << pair << " " << average_movement << " " << movement << " " << close << " " << ct;
    if (average_movement<0.3 && movement > 3) qDebug() << "Average Movementdetect " <<  pair << " " << average_movement << " " << movement << " " << close << " " << ct;
    if (max_movement+0.4 < movement && max_movement <= 4) {
        //ui->transferLog->appendPlainText("Max Movementdetect " + pair + " max before " + QString::number(max_movement) + "% last candle " + QString::number(movement) + "% price " + close + " rsi " + QString::number(rsi) + " " + ct.toString());
        //qDebug() << "Max Movementdetect " << pair << " " << max_movement << "% " << movement << "% " << close << " " << ct;
    }
    // && max_movement+2 > movement && high/low < 1.10
    //if (high/low > low_high) qDebug() << pair << " " << QLocale(QLocale::English).toString(rise,'F',2)+"%" << " rise " << ct.toString();

    // Blacklist pump detector logic
    if (high/low > low_high && firstclose<lastclose1 && lastclose2>lastclose1 && lastclose1/ten_minus > candles_10 && !pumpdetector)
        ui->transferLog->appendPlainText("Blacklist would "+pair+" close-1 "+QLocale(QLocale::English).toString(lastclose2,'F',2)+" lastclose "+QLocale(QLocale::English).toString(lastclose1,'F',2) );
    if (high/low > low_high && firstclose<lastclose1 && lastclose2>lastclose1 && lastclose1/ten_minus > candles_10 && pumpdetector){
        //qDebug() << low << " " << high;
        lastban=QDateTime::currentDateTime();
        isblacklist=true;
        ui->transferLog->appendPlainText("Blacklist added "+pair+" close-1 "+QLocale(QLocale::English).toString(lastclose2,'F',2)+" lastclose "+QLocale(QLocale::English).toString(lastclose1,'F',2)+" "+lastban.toString() );
        savesettings("isblacklist",isblacklist);
        savesettings("lastban",lastban);
        return true;
    }
    return false;
}


bool MainWindow::blacklistcoinlogic(QString coin, bool soldbystoploss)
{
    if (!blacklistdisplay.contains(pair)) {

    }
    return false;
}

bool MainWindow::reloadlogic(bool nowredcandles)
{
    /*How many BTC candles red since last loss to stopbot==that hvere last bot loss+redcandles happend on current candle autocalc in now with close.
       percent of timeframe elapset after stopbot to determent if green or red if green after time of hour and redcandles==elapset=lastredcandles
       trenger average persent of growth from all coins in whitelist
       Blacklist coin after two candles hitting stoploss
       */

    QString autoserversrestart=loadsettings("autoserversrestart").toString();
    int lastredcandles=loadsettings("redcandles").toInt();
    int timeframenr=loadsettings("timeframe").toString().mid(1,1).toInt();
    int redcandles = loadsettings("redcandles").toInt();
    QTime ct=QTime::currentTime();
    QStringList servers=loadsettings("servers").toStringList();
    bool runloop=true;
     bool enablelogic=loadsettings("autorestart").toBool();
    if (servers.isEmpty()) runloop=false;
    if (runloop && enablelogic) {
        if (lastredcandles == nowredcandles && loadsettings("autorestart").toBool())
            for(auto & s : servers) {
                if (autoserversrestart.contains(s)) {
                    if (timeframenr==5) if ((ct.minute()-100)*100 > 25) qDebug() << "readloadlogic timeframe 5m " << nowredcandles;
                }
            }
        }
    return false;
}

bool MainWindow::stopbuylogic(bool nowgreencandles, int average_percent, int downturn)
{
    QString autoserversrestart=loadsettings("autoserversrestart").toString();
    QTime ct=QTime::currentTime();
    QStringList servers=loadsettings("servers").toStringList();
    bool runloop=true;
    if (servers.isEmpty()) runloop=false;
    bool enablelogic=loadsettings("autorestart").toBool();
    int timeframenr=loadsettings("timeframe").toString().mid(0,1).toInt();
    if (runloop && enablelogic) {
        //if (timeframenr==1)
        //if ((ct.minute()-100)*100 > 25)
        //qDebug() << "stopbuylogic timeframe 1h "+pair+" average percent "+QString::number(average_percent) << "% up/down level a" << QString::number(downturn) << " " << ct.toString();
        for(auto & s : servers) {
            if (autoserversrestart.contains(s)) {
                 //if (botstopped && nowgreencandles) strat_command("reload_config","","post",s);
                 if (timeframenr==5) if ((ct.minute()-100)*100 > 25) qDebug() << "stopbuylogic timeframe 5m "+QString::number(average_percent);
                 if (timeframenr==1) if ((ct.minute()-100)*100 > 25) {
                     qDebug() << "stopbuylogic timeframe 1h "+pair+" "+QString::number(average_percent) << "% " << QString::number(downturn);

                 }

            }
        }
    }
    return false;
}


void MainWindow::ctrl_whitelist(QJsonValue whitelist)
{
    QString tmppair;
    QStringList wlist;
    timeframe="1h";
    limit=33;
    tot_average_percent=0;
    tot_downturn=0;
    tot_pair_whitelist=0;
    tot_movepr=0;
    ui->message->setText("Timer running...Please wait");
    ui->seekAll->setText("Cancel");
    ui->seekAll->setChecked(true);
    for (int i = 0; i<100; i++) {
        commandid=6;
        int pos=whitelist[i].toString().indexOf("/");
        if (pos < 0) break;
        tmppair=whitelist[i].toString();
        pair=whitelist[i].toString().mid(0,pos)+whitelist[i].toString().mid(pos+1,whitelist[i].toString().length()-pos);
        if (!stakelist.contains(whitelist[i].toString().mid(pos+1,whitelist[i].toString().length()-pos))) stakelist.append(whitelist[i].toString().mid(pos+1,whitelist[i].toString().length()-pos));
        startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(3600000*33);
        if(ui->message->isHidden())
            ui->message->show();
        else
            ui->message->hide();
        if (!ui->seekAll->isChecked()) break;
        if (!blacklistdisplay.contains(tmppair)) {
            do_download();
            delay(2000);
        }
        pair=tmppair;
        commandid=5;
    }
    for (int i = 0; i<100; i++) {
        int pos=whitelist[i].toString().indexOf("/");
        if (pos < 0) break;
        tmppair=whitelist[i].toString();
        wlist.append(tmppair);
    }
    QString stake;
    if (!wlist.isEmpty()) stake=wlist.constFirst().mid(wlist.constFirst().indexOf("/")+1,wlist.constFirst().length()-wlist.constFirst().indexOf("/")-1);
    if (!botwhitelist.isEmpty() && botwhitelist.contains(stake)) {

        for ( const auto& i : wlist  ) {
            bool foundcoin=false;
            for ( const auto& b : botwhitelist  )
                if (i==b) foundcoin=true;
            if (!foundcoin) {
                qDebug() << "New coin " << i;
                ui->transferLog->appendPlainText("New coin " + i);
            }
        }
    }
    for ( const auto& i : botwhitelist  ) {
        if (!wlist.contains(i)) botwhitelist.removeAll(i);
    }
    for ( const auto& i : wlist  ) {
        if (!botwhitelist.contains(i)) botwhitelist.append(i);
    }
    if (botwhitelist.contains(stake)) savesettings("whitelist",botwhitelist);
    if(ui->message->isHidden()) ui->message->show();
    if (tot_average_percent != 0) {
        ui->transferLog->appendPlainText("Total average percent " + QString::number(tot_average_percent) + " Total downturn " + QString::number(tot_downturn) + " Average move pr. " + QString::number(tot_movepr/tot_pair_whitelist)+" "+QString::number(tot_pair_whitelist));
        qDebug() << "Total average percent " << tot_average_percent << " Total downturn " << tot_downturn;
    }
    ui->message->setText("Timer run done!");
    ui->seekAll->setChecked(false);
    ui->seekAll->setText("Seek all");
}

void MainWindow::on_pairlist_activated(int index)
{
    pair = ui->pairlist->currentText();
    limit = ui->forwarddays->value()*days;
    commandid=1;
    do_download();
}

void MainWindow::timerdone()
{
    timeframe="1h";
    days=24;
    pair="BTCUSDT";
    searchon=true;
    startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(3600000*33);
    QDateTime ct=QDateTime::currentDateTime();
    today=true;
    limit=33;
    serverlist=loadsettings("servers").toStringList();
    //qDebug() << stopbot << " " << botstopped;
    QString status;
    if (botstopped) status="True";
    else status="False";
    ui->transferLog->appendPlainText("Timer execute - Bot stopped: "+status+" Time "+QTime::currentTime().toString());
    commandid=1;
    do_download();
    today=false;
    if (!permblacklist.isEmpty() && loadsettings("pumpdetector").toBool()) {
        for ( const auto& i : permblacklist  )
            for ( const auto& s : serverlist  )
            strat_command("blacklist","{\"blacklist\": [\""+i+"\"]}","post",s);
    }
    delay(2000);
    if (loadsettings("pumpdetector").toBool() || loadsettings("autorestart").toBool()) {
        if (loadsettings("pumpdetector").toBool()) ui->transferLog->appendPlainText("Running pump detector, please wait.. Candles lookback "+QString::number(limit));
        if (loadsettings("autorestart").toBool()) ui->transferLog->appendPlainText("Running stop/start detect please wait.. Candles lookback "+QString::number(limit));
        on_actionWhitelist_triggered();
    }
    if (!blacklist.isEmpty() && loadsettings("pumpdetector").toBool()) {
        for ( const auto& i : blacklist  ) {
            int c=0;
            for ( const auto& s : serverlist  ) {
                QString stake=stakelist[c];
                qDebug() << stake << " " << stakelist << " " << c;
                if (stake == i.mid(i.length()-4,4))
                    strat_command("blacklist","{\"blacklist\": [\""+i+"\"]}","post",s);
                c++;
            }
        }
    }
    //qDebug() << lastban << " " << loadsettings("pumpdetector").toBool() << " " << isblacklist;
    if (lastban < ct.addSecs(-loadsettings("banreload").toInt()*3600) && loadsettings("pumpdetector").toBool() && isblacklist) {
        isblacklist=false;
        blacklistdisplay="";
        savesettings("activeblacklist",blacklistdisplay);
        savesettings("isblacklist",isblacklist);
        lastban=QDateTime::currentDateTime();
        savesettings("lastban",lastban);
        searchon=false;
        on_actionReload_config_triggered();
    }
    //qDebug() << lastban << " " << ct.addSecs(-loadsettings("banreload").toInt()*3600) << " " << loadsettings("pumpdetector").toBool() << " " << isblacklist;
    searchon=false;
}

void MainWindow::reload_pressed()
{
    customtimeframe=true;
    if (ui->timeframes->currentText() == "5m") {
        timeframe = "1h";
        days=24;
    }
    refresh();
}

void MainWindow::refresh()
{
    QDateTime edt=QDateTime(ui->startdate->date(),QTime::currentTime());
    if (today) edt=QDateTime(QDate::currentDate(),QTime::currentTime());
    pair = ui->pairlist->currentText();
    double forward_days = ui->forwarddays->value();
    if (forward_days <= 41 && !customtimeframe) {
        timeframe = "1h";
        days=24;
    } else if (forward_days >= 42 && forward_days <= 82 && !customtimeframe) {
        timeframe = "2h";
        days=12;
    } else if (forward_days >= 83 && forward_days <= 164 && !customtimeframe) {
        timeframe = "4h";
        days=6;
    } else if (forward_days >= 165 && forward_days <= 329 && !customtimeframe) {
        timeframe = "8h";
        days=3;
    } else if (!customtimeframe) {
        timeframe = "1d";
        days=1;
    }
    if (customtimeframe) {
        timeframe = ui->timeframes->currentText();
        if (timeframe=="1h") days=24;
        if (timeframe=="2h") days=12;
        if (timeframe=="4h") days=6;
        if (timeframe=="8h") days=3;
        if (timeframe=="1d") days=1;
    }

    limit = forward_days*days;
    startdate = edt.toMSecsSinceEpoch();
    QDate cd = QDate::currentDate();
    int today=(QDateTime::currentDateTime().currentMSecsSinceEpoch()-startdate)/86400000;
    cd = cd.addDays((limit/days)-today);
    ui->message->setText("Forward date: "+ ui->startdate->date().toString("ddd d MMM yy"));
    if ((limit > 1000 && customtimeframe)) {
        if (limit > 1000 && customtimeframe) ui->transferLog->appendPlainText("ERROR! Custom timeframe out of scope! Reduce days\n or use bigger timeframe.\n");
        customtimeframe=false;
    } else {
        if (cd > QDate::currentDate()) {
            cd = QDate::currentDate();
            ui->startdate->setDate(cd.addDays(-forward_days));
            edt=QDateTime(ui->startdate->date(),QTime::currentTime());
            limit = forward_days*days;
            startdate = edt.toMSecsSinceEpoch();
            ui->message->setText("Forward date: "+ ui->startdate->date().toString("ddd d MMM yy"));
        }
        customtimeframe=false;
        commandid=1;
        do_download();
    }
}


bool MainWindow::botMonitor(double btc_high_1h, double next_high, double btc_close, double next_close, int i)
{
    int mincandle=limit-3;
    QString btc=QString::number(btc_high_1h);
    //qDebug() << btc.mid(3,btc.length()-3);
    if (btc.mid(3,btc.length()-3) == "00" && mincandle<=i && ((btc_high_1h > next_high || btc_close > next_close) && (i != 23 || btc_close-250 > next_close))) return true;
    //qDebug() << btc.mid(3,btc.length()-3) << " " << btc_high_1h << " " << next_high << " " << btc_close << " " << next_close << " " << i;
    return false;
}

void MainWindow::strat_command(QString command, QString param, QString get_post, QString server)
{
    botcommand=command;
    ui->transferLog->appendPlainText("Running "+command+" on server "+server);
    QString keys=loadsettings("apikey").toString();
    QUrl url = QUrl(QString("http://"+server+"/api/v1/"+command));
    QString arg="Basic "+keys;
    QByteArray jsonstring=param.toUtf8();
    QNetworkRequest request(url);
    manager->connectToHost(server.mid(0,server.indexOf(":")),server.mid(server.indexOf(":")+1,4).toInt());


    request.setHeader(QNetworkRequest::ContentTypeHeader,QString("application/json"));
    request.setRawHeader("accept", "application/json");
    request.setRawHeader(QByteArray("Authorization"), arg.toUtf8());
    if (get_post == "get") manager->get(request);
    if (get_post == "post") manager->post(request,param.toUtf8());
    delay(1000);
}

void MainWindow::on_forwarddays_editingFinished()
{
    //refresh();
}

void MainWindow::on_startdate_editingFinished()
{
    //refresh();
}


void MainWindow::on_timeframes_activated(int index)
{
    customtimeframe=true;
    //refresh();
}

void MainWindow::delay(int msec)
{
    QTime dieTime= QTime::currentTime().addMSecs(msec);
    while (QTime::currentTime() < dieTime)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
}


void MainWindow::on_rsi_calc_pressed()
{
    double candles=0;
    timeframe = ui->timeframes->currentText();
    if (timeframe=="5m") candles=2.75;
    if (timeframe=="1h") candles=33;
    if (timeframe=="2h") candles=66;
    if (timeframe=="4h") candles=132;
    if (timeframe=="8h") candles=364;
    if (timeframe=="1d") candles=792;
    limit=33;
    startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(3600000*candles);
    commandid=1;
    if (ui->seekAll->isChecked() && !searchon) {
        ui->transferLog->appendPlainText("RSI search < "+QString::number(ui->rsi->value())+" - Timeframe "+ timeframe);
        ui->message->setText("RSI searching...Please wait");
        QString tmpPair=pair;
        ui->reload->setHidden(true);
        ui->seekAll->setText("Cancel");
        ui->timeframes->setHidden(true);
        for ( const auto& i : pairlist  ) {
            if(ui->message->isHidden())
                ui->message->show();
            else
                ui->message->hide();
          pair=i;

          do_download();
          ui->pairlist->setCurrentText(pair);
          if (!ui->seekAll->isChecked()) break;
          delay(1000);
        }
        if(ui->message->isHidden()) ui->message->show();
        ui->transferLog->appendPlainText("------------------------");
        ui->seekAll->setChecked(false);
        ui->reload->setHidden(false);
        ui->seekAll->setText("Seek all");
        ui->timeframes->setHidden(false);
        pair=tmpPair;
        ui->pairlist->setCurrentText(pair);
        ui->message->setText("RSI search done!");
    } else do_download();

}

void MainWindow::on_coffee_clicked()
{
    QMessageBox msgBox;
    QClipboard *clipboard=0;
    msgBox.setWindowTitle("Coffee");
    msgBox.setText("A coffee for creator \nBTC 1HJ5xJmePkfrYwixbZJaMUcXosiJhYRLbo\nETH/USDT 0x425c98102c43cd4d8e052Fd239B016dCb6CDa597\nAppreciated");
    QAbstractButton* pButtonYes = msgBox.addButton("Copy to clipboard", QMessageBox::YesRole);
    msgBox.exec();
    if (msgBox.clickedButton()==pButtonYes) {
        clipboard->setText("A coffee for creator \nBTC 1HJ5xJmePkfrYwixbZJaMUcXosiJhYRLbo\nETH/USDT 0x425c98102c43cd4d8e052Fd239B016dCb6CDa597\nAppreciated");
    }
}

void MainWindow::on_actionStopbuy_triggered()
{
        botstopped=true;
        commandid=2;
        for ( const auto& s : serverlist  )
            strat_command("stopbuy","{\"tradeid\": \"all\"}","post",s);
        ui->transferLog->appendPlainText("Stopbuy!");
}

void MainWindow::on_actionReload_config_triggered()
{
    botstopped=false;
    commandid=2;
    for ( const auto& s : serverlist  )
        strat_command("reload_config","","post",s);
    ui->transferLog->appendPlainText("Reload_config!");
}

void MainWindow::forcebuy(QString pair, double price, QString server)
{
    strat_command("forcebuy","{\"pair\": \""+pair+"\",\"price\": "+QString::number(price)+"}","post",server);
}

void MainWindow::on_actionForcesell_all_triggered()
{
    QMessageBox msgBox;
    msgBox.setWindowTitle("Forcesell all!!");
    msgBox.setText("Are you sure you wanna Forcesell all?");
    QAbstractButton* pButtonYes = msgBox.addButton("Yes", QMessageBox::YesRole);
    QAbstractButton* pButtonNo = msgBox.addButton("No", QMessageBox::NoRole);
    msgBox.exec();
    if (msgBox.clickedButton()==pButtonYes) {
        commandid=2;
        for ( const auto& s : serverlist  )
            strat_command("forcesell","{\"tradeid\": \"all\"}","post",s);
        ui->transferLog->appendPlainText("Forcesell all!");
    }
}

void MainWindow::on_settings_clicked()
{
    settingsDialog settingsdialog;
    //QObject::connect(&settingsdialog, SIGNAL(destroyed()), this, SLOT(reload_model()));
    settingsdialog.setModal(true); // if nomodal is needed then create pointer inputdialog *datesearch; in mainwindow.h private section, then here use inputdialog = new datesearch(this); datesearch.show();
    settingsdialog.exec();
}

void MainWindow::on_actionList_status_triggered()
{
    for ( const auto& s : serverlist  )
        strat_command("status","","get",s);
    //strat_command("blacklist","{\"blacklist\": [\"ETH/USDT\"]}","post");
    ui->transferLog->appendPlainText("Status table");
}

void MainWindow::on_actionWhitelist_triggered()
{
    commandid=5;
    blacklist.clear();

    for ( const auto& s : serverlist  )
        strat_command("whitelist","","get",s);
    ui->transferLog->appendPlainText("Blacklisted ");
    if (!blacklistdisplay.isEmpty())
        ui->transferLog->appendPlainText(blacklistdisplay);
    else ui->transferLog->appendPlainText("None");
    QTime ct=QTime::currentTime().addMSecs(timer->remainingTime());

    ui->transferLog->appendPlainText("Next reload "+ lastban.addSecs(loadsettings("banreload").toInt()*3600).toString()+" Next timer run "+ct.toString());
}
