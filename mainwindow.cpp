#include "mainwindow.h"
#include <QMessageBox>
#include <QAbstractButton>
#include <QPushButton>
#include <QtCore>
#include "./ui_mainwindow.h"
#include <QAction>

QString appgroup="buysellmonitor";
QString filename="candledata.json",pair="BTCUSDT",timeframe="1h",botcommand="", blacklistdisplay="",stake, exchange="binance";

long startdate;
QDateTime lastban=QDateTime::currentDateTime();
int limit=24,days=24, commandid=0,  tot_average_percent, tot_downturn, tot_pair_whitelist_pos, tot_pair_whitelist_neg, mSecDay=3600000; //3600000
double tot_movepr_pos=0, tot_movepr_neg=0;
QTimer *timer;
QStringList timeframes={"5m","1h","2h","4h","8h","1d"}, blacklist, permblacklist, serverlist, botwhitelist, stakelist, coinlist;
//={"ROSE/USDT","ROSE/BUSD","SOL/BUSD","SRM/BUSD","CRV/BUSD","ATOM/BUSD","CRV/USDT","ATOM/USDT"};
bool customtimeframe=false, stopbot=false, botstopped=false, servererror=false, today=false,
timeron=true, searchon=false, firstrun=true, isblacklist=false, stratget;

QStringList pairlist;
/*{"1INCHUSDT","AAVEUSDT","ADAUSDT","ALGOUSDT","ALICEUSDT","ALPHAUSDT","ANKRUSDT","ANTUSDT","ARUSDT","ARDRUSDT","ATOMUSDT",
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
                        "ZRXUSDT"};*/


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
    pairlist=readpairfromfile();
    pairlist.append(pair);
    pairlist.sort();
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
    ui->rsi->setValue(40);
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

// https://api.kucoin.com/api/v1/market/candles?type=1hour&symbol=BTC-USDT&startAt=1566703297&endAt=1566789757
void MainWindow::do_download()  // Docs https://binance-docs.github.io/apidocs/spot/en/
{
    QUrl url;
    botcommand="";
    stratget=true;
    if (pair == "BTC") qDebug() << pair << "  Pair wrong";
    if (exchange=="binance")
     url = QUrl(QString("https://www.binance.com/api/v3/klines?symbol="+pair+"&interval="+timeframe+"&limit="+QString::number(limit)+"&startTime="+QString::number(startdate)));
    else if (exchange=="kucoin") {
        if (timeframe == "5m") timeframe = "5min";
        if (timeframe == "1h") timeframe = "1hour";
        if (timeframe == "2h") timeframe = "2hour";
        if (timeframe == "4h") timeframe = "4hour";
        if (timeframe == "8h") timeframe = "8hour";
        if (timeframe == "1d") timeframe = "1day";
        if (pair.contains("USDT")) pair=pair.mid(0,pair.length()-4)+"-"+pair.mid(pair.length()-4,pair.length());
        startdate=startdate/1000;
        url = QUrl(QString("https://api.kucoin.com/api/v1/market/candles?symbol="+pair+"&type="+timeframe+"&startAt="+QString::number(startdate)));
        //qDebug() << url;
    }
    QString szFull=QDateTime::fromMSecsSinceEpoch(startdate).toString("dddd d MMMM yyyy hh:mm:ss");
    //qDebug() << szFull << " " << url;
    QNetworkRequest request(url);
    if (exchange!="") manager->get(request);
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
    double low,high,open,close,previous_close=0,previous_high=0, highchange=0;
    QDateTime dt;
    QTime ct=QTime::currentTime();
    //stopbot=false;
    double lowprice=0,highprice=0,lowopen=0,highopen=0,lowclose=0,highclose=0, averageprice=0, opentimestamp,closetimestamp;
    QString QHigh_date, QLow_date,QOpen_low_date,QOpen_high_date,QClose_low_date,QClose_high_date,qstarttime,Qopen,Qhigh,Qlow,Qclose;
    int start=0,end=limit,i=0;
    if (exchange=="binance") {
        start=0;
        end=limit;
        i=start;
    } else if (exchange=="kucoin") {
        start=limit-1;
        end=-1;
        i=start;
    }
    while (i!=end)
    {
        //qDebug() << jsonDoc[i][1] << " " << jsonDoc[i][2].toString() << " " << jsonDoc[i][3].toString() << " " << jsonDoc[i][4].toString();
        int timef=timeframe.mid(0,1).toInt();
        if (timeframe.contains("hour")) timef*=60;
        if (timeframe.contains("day")) timef*=60*24;
        if (exchange=="binance") {
            Qopen = jsonDoc[i][1].toString(); // 1=open
            Qhigh = jsonDoc[i][2].toString(); // 2=high
            Qlow = jsonDoc[i][3].toString(); // 3=low
            Qclose = jsonDoc[i][4].toString(); // 4=close
            opentimestamp = jsonDoc[i][0].toDouble(); // open time
            closetimestamp = jsonDoc[i][6].toDouble(); // close time
        }
        if (exchange=="kucoin") {
            Qopen = jsonDoc["data"][i][1].toString(); // 1=open
            Qclose = jsonDoc["data"][i][2].toString(); // 2=close
            Qhigh = jsonDoc["data"][i][3].toString(); // 3=high
            Qlow = jsonDoc["data"][i][4].toString(); // 4=low

            QString ots=jsonDoc["data"][i][0].toString(); // open time
            opentimestamp = ots.toDouble()*1000;
            closetimestamp = ots.toDouble()*1000+(timef*60); // close time

            //qDebug() << Qopen << " " << Qclose << " " << Qhigh << " " << Qlow << " " << opentimestamp << " " << closetimestamp;
        }
        rsi_list.append(QString::number(Qclose.toDouble()-Qopen.toDouble()));
        //if (i==0) rsi_list.append(QString::number(Qclose.toDouble()-Qopen.toDouble()));
        //if (i>0) rsi_list.append(QString::number(Qclose.toDouble()-previous_close));
        low = Qlow.toDouble();
        high = Qhigh.toDouble();
        open = Qopen.toDouble();
        close = Qclose.toDouble();
        averageprice+=low+high;

        dt.setMSecsSinceEpoch(startdate);
        qstarttime = dt.toString("ddd d MMM - hh:mm");

        dt.setMSecsSinceEpoch(opentimestamp);
        QLow_date = dt.toString("ddd d MMM - hh:mm");
        dt.setMSecsSinceEpoch(closetimestamp);
        QHigh_date = dt.toString("ddd d MMM - hh:mm");
        //qDebug()  << "Starttime " << qstarttime << " from " << QLow_date << " to " << QHigh_date;

        if (lowprice > low || lowprice == 0) {
            lowprice=low;

            dt.setMSecsSinceEpoch(opentimestamp);
            QLow_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (highprice < high) {
            highprice=high;
            dt.setMSecsSinceEpoch(opentimestamp);
            QHigh_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (lowopen > open || lowopen == 0) {
            lowopen=open;
            dt.setMSecsSinceEpoch(opentimestamp);
            QOpen_low_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (highopen < open) {
            highopen=open;
            dt.setMSecsSinceEpoch(opentimestamp);
            QOpen_high_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (lowclose > close || lowclose == 0) {
            lowclose=close;
            dt.setMSecsSinceEpoch(closetimestamp);
            QClose_low_date = dt.toString("ddd d MMM - hh:mm");
        }
        if (highclose < close) {
            highclose=close;
            dt.setMSecsSinceEpoch(closetimestamp);
            QClose_high_date = dt.toString("ddd d MMM - hh:mm");
        }
        double tmpchange=0;
        if (previous_close > 0) tmpchange=(close/previous_close*100)-100;
        if (tmpchange < 0) tmpchange=tmpchange*-1;
        if (tmpchange>highchange) highchange=tmpchange;
        //if (pair=="BTC"+stake) qDebug() << pair << " " << previous_high << " " << high << " " << previous_close << " " << close << " " << i;

        if (pair=="BTC"+stake && botMonitor(previous_high,high,previous_close,close, i)) {
            stopbot=true;
            qDebug() << previous_high << " " << high << " " << previous_close << " " << close << " " << i;
        }
        if (stopbot && pair=="BTC"+stake && i==32) {
            double percent_change_close=(close/previous_close*100)-100;
            double btc_reload=loadsettings("btc_reload").toDouble();
            if (percent_change_close>btc_reload) stopbot=false;
        }
        previous_high=Qhigh.toDouble();
        previous_close=Qclose.toDouble();
        if (exchange=="binance") i++;
        if (exchange=="kucoin") i--;
    }
    double rsi=0;
    if (limit==33) rsi = calc_rsi(rsi_list);
    //if (limit == 33 && rsi < loadsettings("rsi_stop_nr").toInt() && loadsettings("enablestop").toBool() && pair == "BTCUSDT") stopbot=true;
    if (stopbot && !botstopped && loadsettings("enablestop").toBool()) {
        botstopped=true;
        qDebug() << rsi;
        for ( const auto& s : serverlist  )
            strat_command("stopbuy","","post",s);
        //if (searchon) strat_command("forcesell","{\"tradeid\": \"all\"}");
        ui->transferLog->appendHtml("<b>BotStopped!</b>");
    }
    if (!stopbot && botstopped && loadsettings("enablestop").toBool()) {
        botstopped=false;
        for ( const auto& s : serverlist  )
            strat_command("reload_config","","post",s);
        ui->transferLog->appendHtml("<b>BotReloaded!</b>");
    }
    averageprice = averageprice/limit/2;
    QDate cd = QDate::currentDate();
    int today=(QDateTime::currentDateTime().currentMSecsSinceEpoch()+startdate)/86400000;
    cd = cd.addDays(-(limit/days)-today);
    int trailingZeros=2;
    if (previous_close<0.001) trailingZeros=7;
    if (previous_close<0.1&&previous_close>0.001) trailingZeros=5;
    //qDebug() << trailingZeros << " " << previous_close;
    double percent_change=(highclose/lowclose*100)-100;
    if (!ui->seekAll->isChecked() && !searchon) {
        ui->transferLog->appendHtml("Timeframe: <b>"+timeframe+"</b> - Number of candles: "+QString::number(limit));
        ui->transferLog->appendHtml("Pair: <b>"+pair+"</b> Startdate: "+ui->startdate->date().toString("ddd d MMM"));
        //ui->transferLog->appendHtml("--- Low ---");
        ui->transferLog->appendHtml("Last close: "+QLocale(QLocale::English).toString(previous_close,'F',trailingZeros));
        ui->transferLog->appendHtml("Lowest price: "+ QLocale(QLocale::English).toString(lowprice,'F',trailingZeros) + " Date: " + QLow_date);
        ui->transferLog->appendHtml("Lowest open: "+ QLocale(QLocale::English).toString(lowopen,'F',trailingZeros) + " Date: " + QOpen_low_date);
        ui->transferLog->appendHtml("Lowest close: "+ QLocale(QLocale::English).toString(lowclose,'F',trailingZeros) + " Date: " + QClose_low_date);
        //ui->transferLog->appendHtml("--- High ---");
        ui->transferLog->appendHtml("Average price: "+ QLocale(QLocale::English).toString(averageprice,'F',trailingZeros));
        if (limit==33) ui->transferLog->appendHtml("RSI: "+ QLocale(QLocale::English).toString(rsi,'F',2));
        ui->transferLog->appendHtml("Highest price: "+ QLocale(QLocale::English).toString(highprice,'F',trailingZeros) + " Date: " + QHigh_date);
        ui->transferLog->appendHtml("Highest open: "+ QLocale(QLocale::English).toString(highopen,'F',trailingZeros) + " Date: " + QOpen_high_date);
        ui->transferLog->appendHtml("Highest close: "+ QLocale(QLocale::English).toString(highclose,'F',trailingZeros) + " Date: " + QClose_high_date);

        ui->transferLog->appendHtml("Percent change: "+ QLocale(QLocale::English).toString(percent_change,'F',2)+"%");
        ui->transferLog->appendHtml("------------------------");
    } else {
        if (ui->rsi->value() >= rsi && loadsettings("enablestop").toBool() && !searchon) {
            ui->transferLog->appendHtml(pair+" Last close "+QLocale(QLocale::English).toString(previous_close,'F',trailingZeros)+" RSI "+QLocale(QLocale::English).toString(rsi,'F',2));
        }
        if (searchon) {
            double percent_change_close=(highclose/lowclose*100)-100;
            double maxpercentchange=loadsettings("maxpercentchange").toDouble();

            //if (percent_change_close < maxpercentchange) ui->transferLog->appendHtml( pair + " Max change % " + QLocale(QLocale::English).toString(percent_change_close,'F',2)+"% RSI "+QLocale(QLocale::English).toString(rsi,'F',2)+" - " + ct.toString());
            if (highchange > maxpercentchange && ui->rsi->value() > rsi) ui->transferLog->appendHtml( pair + " Max change % " + QLocale(QLocale::English).toString(percent_change_close,'F',2)+"% RSI "+QLocale(QLocale::English).toString(rsi,'F',2)+" - " + ct.toString());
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
        QByteArray rawtable=reply->readAll();
        ui->transferLog->appendHtml("ERROR!");
        ui->transferLog->appendHtml(reply->errorString());
        ui->transferLog->appendHtml(rawtable);
        qDebug() << "Error: " << reply->error() <<
        ", Message: " << reply->errorString() <<
        ", Code: " << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() <<
        ", Description: " << rawtable;

    }
    else
    {
        //ui->transferLog->appendHtml(reply->header(QNetworkRequest::ContentTypeHeader).toString());
        //ui->transferLog->appendHtml(reply->header(QNetworkRequest::LastModifiedHeader).toDateTime().toString());
        //ui->transferLog->appendHtml(reply->header(QNetworkRequest::ContentLengthHeader).toString());
        //ui->transferLog->appendHtml(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toString());
        //ui->transferLog->appendHtml(reply->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toString());
        //ui->transferLog->appendHtml("OK");

        QFile *file = new QFile(filename);
        if (file->error()) qDebug() << file->errorString();
        QByteArray data=reply->readAll();
        QJsonParseError parserError;
        QJsonDocument cryptolist;
        if (stratget) cryptolist = QJsonDocument::fromJson(data, &parserError);
        if(file->open(QFile::WriteOnly))
        {
            file->write(data);
            file->flush();
            file->close();
        }
        delete file;
        //qDebug() << commandid;
        QJsonDocument jsonDoc = ReadJson(filename);

        //qDebug() << jsonDoc["data"] << " " << jsonDoc["data"].isArray() << " " << jsonDoc.array();
        /*if (commandid==3 && !jsonDoc.isEmpty()) {
            //qDebug() << jsonDoc.array().count();
            qDebug() << ispump(jsonDoc);
        }*/
        //qDebug() << commandid;
        if (commandid==5 && !cryptolist.isEmpty()) ctrl_whitelist(cryptolist["whitelist"]);
        if (commandid==6 && !cryptolist.isEmpty()) {
            //qDebug() << pair;
            if (ispump(cryptolist) && loadsettings("pumpdetector").toBool()) {
                QString tmppair=pair.mid(0,pair.length()-4)+"/"+pair.mid(pair.length()-4,4);
                int pos=tmppair.indexOf("-");
                if (pos > 0) tmppair.remove("-");
                blacklist.append(tmppair);
                if (!blacklistdisplay.contains(tmppair)) blacklistdisplay += tmppair + " ";
                savesettings("activeblacklist",blacklistdisplay);
            }
            commandid=5;
        }
        if (botcommand == "status" && !cryptolist.isEmpty()) {
            for (int i=0;i<cryptolist.array().count() ;i++ ) {
                ui->transferLog->appendHtml(QString::number(cryptolist[i]["trade_id"].toDouble()));
                ui->transferLog->appendHtml(cryptolist[i]["pair"].toString());
                int pos=cryptolist[i]["pair"].toString().indexOf("/");
                pair=cryptolist[i]["pair"].toString().mid(0,pos)+cryptolist[i]["pair"].toString().mid(pos+1,cryptolist[i]["pair"].toString().length()-pos);
                //qDebug() << pair;
                //qDebug() << "Array count " << jsonDoc.array().count();
                timeframe="1h";
                limit=33;
                startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(mSecDay*33);
                commandid=3;
                do_download();
            }
        }
        if (!cryptolist["status"].toString().isEmpty()) ui->transferLog->appendHtml(cryptolist["status"].toString());
        if (botcommand.isEmpty()) process_json();
    }

    reply->deleteLater();
}

bool MainWindow::ispump(QJsonDocument jsonDoc)
{
    double firstclose,lastclose1, lastclose2, lastclose3, low=1000000,
            high=0, ten_minus=0, previous_movement=0, movement=0,previous_close=0,
            average_movement=0, max_movement=0, avrvol=0,lastvol=0,livevol=0,greencandle=0,
            opentimestamp,closetimestamp, prsup=0, prsdown=0;
    int movementlogic=0, redcandles=0, downturn=0;
    QString qfirstclose,qlastclose1, qlastclose2, qlastclose3, Qclose, qten_minus, qvolumn, qopentime, qclosetime, qstarttime,Qopen;
    QStringList rsi_list;
    //delay(1000);
    QTime ct=QTime::currentTime();
    QDateTime dt;
    bool enablestop=loadsettings("enablestop").toBool();
    int lookback = loadsettings("lookbackcandles").toInt();
    int start=0,end=limit,i=0;
    if (exchange=="binance") {
        start=0;
        end=limit;
        i=start;
    } else if (exchange=="kucoin") {
        start=limit-1;
        end=-1;
        i=start;
    }
    while (i!=end)
    {
        int timef=timeframe.mid(0,1).toInt();
        if (timeframe.contains("hour")) timef*=60;
        if (timeframe.contains("day")) timef*=60*24;

        if (exchange=="binance") {
            qvolumn = jsonDoc[i][5].toString(); // 0=volumn
            Qopen = jsonDoc[i][1].toString(); // 1=open
            Qclose = jsonDoc[i][4].toString();
            opentimestamp = jsonDoc[i][0].toDouble(); // open time
            closetimestamp = jsonDoc[i][6].toDouble(); // close time

            if (i==0) qfirstclose = jsonDoc[i][4].toString(); // 4=close firstcandle, oldest one
            if (i==limit-1) qlastclose1 = jsonDoc[i][4].toString(); // 4=close lastcandle-1
            if (i==limit-2) qlastclose2 = jsonDoc[i][4].toString(); // 4=close lastcandle-2
            if (i==limit-3) qlastclose3 = jsonDoc[i][4].toString(); // 4=close lastcandle-3
            if (i==limit-lookback) qten_minus = jsonDoc[i][4].toString(); // 4=close lastcandle-lookback

            if (i>limit-6 && i<limit-2) {
                //qDebug() << pair << " " << (Qopen.toDouble() / Qclose.toDouble()*100)-100 << " " << i;
                if (prsup < (Qclose.toDouble() / Qopen.toDouble()*100)-100) prsup=(Qclose.toDouble() / Qopen.toDouble()*100)-100;
            }
            if (i>limit-2 && i<limit) {
                //qDebug() << pair << " " << (Qopen.toDouble() / Qclose.toDouble()*100)-100 << " " << i;
                if (prsdown > (Qclose.toDouble() / Qopen.toDouble()*100)-100) prsdown=(Qclose.toDouble() / Qopen.toDouble()*100)-100;
            }
        }
        if (exchange=="kucoin") {
            qvolumn = jsonDoc["data"][i][5].toString(); // 0=volumn
            Qopen = jsonDoc["data"][i][1].toString(); // 1=open
            Qclose = jsonDoc["data"][i][2].toString();
            QString ots=jsonDoc["data"][i][0].toString(); // open time
            opentimestamp = ots.toDouble()*1000;
            closetimestamp = ots.toDouble()*1000+(timef*60); // close time

            if (i==limit-1) qfirstclose = jsonDoc["data"][i][2].toString(); // 2=close
            if (i==0) qlastclose1 = jsonDoc["data"][i][2].toString(); // 2=close
            if (i==1) qlastclose2 = jsonDoc["data"][i][2].toString(); // 2=close
            if (i==2) qlastclose3 = jsonDoc["data"][i][2].toString(); // 2=close
            if (i==lookback) qten_minus = jsonDoc["data"][i][2].toString(); // 2=close

            if (i<5 && i>1) {
                //qDebug() << pair << " " << (Qopen.toDouble() / Qclose.toDouble()*100)-100 << " " << i;
                if (prsup < (Qclose.toDouble() / Qopen.toDouble()*100)-100) prsup=(Qclose.toDouble() / Qopen.toDouble()*100)-100;
            }
            if (i==0) {
                //qDebug() << pair << " " << (Qopen.toDouble() / Qclose.toDouble()*100)-100 << " " << i;
                if (prsdown > (Qclose.toDouble() / Qopen.toDouble()*100)-100) prsdown=(Qclose.toDouble() / Qopen.toDouble()*100)-100;
            }
        }



        dt.setMSecsSinceEpoch(startdate);
        qstarttime = dt.toString("ddd d MMM - hh:mm");

        dt.setMSecsSinceEpoch(opentimestamp);
        qopentime = dt.toString("ddd d MMM - hh:mm");
        dt.setMSecsSinceEpoch(closetimestamp);
        qclosetime = dt.toString("ddd d MMM - hh:mm");
        //qDebug() << "Starttime " << qstarttime << " from " << qopentime << " to " << qclosetime;


        if (low > Qclose.toDouble()) low = Qclose.toDouble();
        if (high < Qclose.toDouble()) high = Qclose.toDouble();
        if (Qopen.toDouble()>Qclose.toDouble()) redcandles++;  // red candle

        //if (i==0) qDebug() << pair << " fistvolumn " << qvolumn;
        //if (i==16) qDebug() << "middlevolumn " << qvolumn;
        //if (i==limit-2) qDebug() << "endvolumn " << qvolumn;
        if (exchange=="binance") {
            if (i>limit-7 && i<limit-2) avrvol+=qvolumn.toDouble();
            if (i==limit-2) lastvol=qvolumn.toDouble();
            if (i==limit-1) livevol=qvolumn.toDouble();
        }
        if (exchange=="kucoin") {
            if (i<6 && i>1) avrvol+=qvolumn.toDouble();
            if (i==1) lastvol=qvolumn.toDouble();
            if (i==0) livevol=qvolumn.toDouble();
        }
        // detect start of a pump
        //if (i==0)
        rsi_list.append(QString::number(Qclose.toDouble()-Qopen.toDouble()));
        //if (i>0) rsi_list.append(QString::number(Qclose.toDouble()-previous_close));
        if (Qopen.toDouble() > 0) movement=(Qclose.toDouble()/Qopen.toDouble()*100)-100;
        else movement=(Qclose.toDouble()/Qopen.toDouble()*100)-100;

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
        previous_close=Qclose.toDouble();
        if (exchange=="binance") i++;
        if (exchange=="kucoin") i--;
    }
    //Calculation of variables
    avrvol=avrvol/5;
    average_movement=average_movement/(limit-1);
    //if (average_movement < 0.4) qDebug() << "Average movement " << pair << " " << average_movement;
    double rsi=calc_rsi(rsi_list);
    firstclose = qfirstclose.toDouble();
    lastclose1 = qlastclose1.toDouble();
    lastclose2 = qlastclose2.toDouble();
    lastclose3 = qlastclose3.toDouble();
    double movepr=(lastclose1/lastclose2*100)-100;
    if (movepr > 0) {
        tot_pair_whitelist_pos++;
        tot_movepr_pos+=movepr;

    }
    else {
        tot_movepr_neg+=movepr;
        tot_pair_whitelist_neg++;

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
    /*if (avrvol<livevol && lastvol/2<livevol && minutes<15 && lastclose2<lastclose1) {
        qDebug() << pair << " average volume < live"
    << QLocale(QLocale::English).toString(avrvol,'F',2) << " last full candle volume " << QLocale(QLocale::English).toString(lastvol,'F',2) << " live candle volume " <<
       QLocale(QLocale::English).toString(livevol,'F',2) << " close2 " << QLocale(QLocale::English).toString(lastclose2,'F',2) << " close1" <<
       QLocale(QLocale::English).toString(lastclose1,'F',2) << " " << ctime.toString();
       //forcebuy(addslashpair(pair),lastclose1,"192.168.3.10:8020");
    }*/
    //if (average_movement<0.1) qDebug() << "Slow movement coin " << pair;
    //if (average_movement+0.5 < movement && average_movement+2 > movement && high/low < 1.10) qDebug() << "Average Movementdetect " << pair << " " << average_movement << " " << movement << " " << close << " " << ct;
    if (average_movement<0.3 && movement > 3) qDebug() << "Average Movementdetect " <<  pair << " " << average_movement << " " << movement << " " << Qclose << " " << ct;
    if (max_movement+0.4 < movement && max_movement <= 4) {
        //ui->transferLog->appendHtml("Max Movementdetect " + pair + " max before " + QString::number(max_movement) + "% last candle " + QString::number(movement) + "% price " + close + " rsi " + QString::number(rsi) + " " + ct.toString());
        //qDebug() << "Max Movementdetect " << pair << " " << max_movement << "% " << movement << "% " << close << " " << ct;
    }
    // && max_movement+2 > movement && high/low < 1.10
    //if (high/low > low_high) qDebug() << pair << " " << QLocale(QLocale::English).toString(rise,'F',2)+"%" << " rise " << ct.toString();

    // Blacklist pump detector logic
    double prsmove2=(lastclose2/lastclose3*100)-100;
    double prsmove=(lastclose1/lastclose2*100)-100;


    double blackpercentdown = loadsettings("black_percentdown").toDouble();
    if (blackpercentdown == 0) blackpercentdown=-2;
    if (high/low > low_high && firstclose<lastclose1 && prsmove < blackpercentdown && lastclose1/ten_minus > candles_10 && !pumpdetector) {
        ui->transferLog->appendHtml("Blacklist would "+pair+" close-1 "+QLocale(QLocale::English).toString(lastclose2,'F',2)+" lastclose "+QLocale(QLocale::English).toString(lastclose1,'F',2) );
        qDebug() << high << "/" << low << ">" << low_high << "&&" << firstclose << "<" << lastclose1 << "&&" << prsmove << "<" << blackpercentdown << "&&" << lastclose1 << "/" << ten_minus << ">" << candles_10 << "&&" << pumpdetector;
        qDebug() << "Check " << pair << "Percent down " << prsmove << " lastclose1 " << lastclose1 <<  " lastclose2 " << lastclose2 << " rsi " << rsi;
    }
    if (prsup>7&&prsdown<blackpercentdown) qDebug() << "pump? " << pair << " three last full candles " << prsup << " last live candle " << prsdown << " rsi " << rsi;
    //qDebug() << pair << " " << prsup << " " << prsdown << " " << rsi;
    if (pair.contains("A_Coin")) {
        qDebug() << high << "/" << low << ">" << low_high << "&&" << firstclose << "<" << lastclose1 << "&&" << prsmove << "<" << blackpercentdown << "&&" << lastclose1 << "/" << ten_minus << ">" << candles_10 << "&&" << pumpdetector;
        qDebug() << "Check " << pair << "Percent down " << prsmove << " lastclose1 " << lastclose1 <<  " lastclose2 " << lastclose2 << " rsi " << rsi;
    }
    if (high/low > low_high && firstclose<lastclose1 && prsmove < blackpercentdown && lastclose1/ten_minus > candles_10 && pumpdetector){
        //qDebug() << low << " " << high;
        lastban=QDateTime::currentDateTime();
        isblacklist=true;
        qDebug() << high << "/" << low << ">" << low_high << "&&" << firstclose << "<" << lastclose1 << "&&" << prsmove << "<" << blackpercentdown << "&&" << lastclose1 << "/" << ten_minus << ">" << candles_10 << "&&" << pumpdetector;
        qDebug() << "Blacklisting " << pair << "Percent down " << prsmove << " lastclose1 " << lastclose1 <<  " lastclose2 " << lastclose2 << " rsi " << rsi;
        ui->transferLog->appendHtml("<b>Blacklist added "+pair+"</b> close-1 "+QLocale(QLocale::English).toString(lastclose2,'F',2)+" lastclose "+QLocale(QLocale::English).toString(lastclose1,'F',2)+" "+lastban.toString() );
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

    QString excludeservers=loadsettings("excludeservers").toString();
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
                if (excludeservers.contains(s)) {
                    if (timeframenr==5) if ((ct.minute()-100)*100 > 25) qDebug() << "readloadlogic timeframe 5m " << nowredcandles;
                }
            }
        }
    return false;
}

bool MainWindow::stopbuylogic(bool nowgreencandles, int average_percent, int downturn)
{
    QString excludeservers=loadsettings("excludeservers").toString();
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
            if (excludeservers.contains(s)) {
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
    QJsonArray whitelistarray;
    bool pumpdetector=loadsettings("pumpdetector").toBool();
    bool enablestop=loadsettings("enablestop").toBool();
    if (pumpdetector) whitelistarray=whitelist.toArray();
    timeframe="1h";
    limit=33;
    tot_average_percent=0;
    tot_downturn=0;
    tot_pair_whitelist_pos=0;
    tot_movepr_pos=0;
    tot_pair_whitelist_neg=0;
    tot_movepr_neg=0;
    ui->message->setText("Timer running...Please wait");
    ui->seekAll->setText("Cancel");
    ui->seekAll->setChecked(true);
    int pos=whitelistarray[1].toString().indexOf("/");
    stake=whitelistarray[1].toString().mid(pos+1,whitelistarray[1].toString().length()-pos);
    if (enablestop && !pumpdetector && stake.isEmpty()) stake="USDT";
    //qDebug() << "Stake " << stake;

    if (!whitelistarray.contains("BTC/"+stake) && stake != "" && enablestop) whitelistarray.append("BTC/"+stake);
    for (int i = 0; i<whitelistarray.count(); i++) {
        commandid=6;
        tmppair=whitelistarray[i].toString();
        int pos=whitelistarray[i].toString().indexOf("/");
        pair=whitelistarray[i].toString().mid(0,pos)+whitelistarray[i].toString().mid(pos+1,whitelistarray[i].toString().length()-pos);
        if (!stakelist.contains(whitelistarray[i].toString().mid(pos+1,whitelistarray[i].toString().length()-pos))) stakelist.append(whitelistarray[i].toString().mid(pos+1,whitelistarray[i].toString().length()-pos));
        startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(mSecDay*33);
        ui->message->setText("Checking pair "+addslashpair(pair));
       /* if(ui->message->isHidden())
            ui->message->show();
        else
            ui->message->hide();*/
        if (!ui->seekAll->isChecked()) break;
        if (!blacklistdisplay.contains(tmppair)) {
            do_download();
            delay(2000);
        }
        pair=tmppair;
        commandid=5;
    }
    for (int i = 0; i<whitelistarray.count(); i++) {
        tmppair=whitelistarray[i].toString();

        wlist.append(tmppair);
        QString coin=wlist[i].mid(0,wlist[i].indexOf("/"));
        if (!coinlist.contains(coin)) coinlist.append(coin);
    }

    if (!wlist.isEmpty()) stake=wlist.constFirst().mid(wlist.constFirst().indexOf("/")+1,wlist.constFirst().length()-wlist.constFirst().indexOf("/")-1);

    if(ui->message->isHidden()) ui->message->show();
    if (tot_downturn != 0) {
        ui->transferLog->appendHtml("Total average percent " + QString::number(tot_average_percent) + " Total downturn " +
                                         QString::number(tot_downturn) + " Average pos move pr. " +
                                         QString::number(tot_movepr_pos/tot_pair_whitelist_pos)+" "+ " Average neg move pr. " +
                                         QString::number(tot_movepr_neg/tot_pair_whitelist_neg));
        //qDebug() << "Total average percent " << tot_average_percent << " Total downturn " << tot_downturn;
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
    startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(mSecDay*33);
    QDateTime ct=QDateTime::currentDateTime();
    today=true;
    limit=33;
    serverlist=loadsettings("servers").toStringList();
    QString status;
    if (botstopped) status="True";
    else status="False";
    ui->transferLog->appendHtml("Timer execute - Bot stopped: "+status+" Time "+QTime::currentTime().toString());
    //commandid=1;
    do_download();
    today=false;
    if (!permblacklist.isEmpty() && loadsettings("pumpdetector").toBool()) {
        for ( const auto& i : permblacklist  )
            for ( const auto& s : serverlist  )
            strat_command("blacklist","{\"blacklist\": [\""+i+"\"]}","post",s);
    }
    delay(2000);
    if (loadsettings("pumpdetector").toBool() || loadsettings("autorestart").toBool() || loadsettings("enablestop").toBool()) {
        if (loadsettings("pumpdetector").toBool()) ui->transferLog->appendHtml("Running pump detector, please wait.. Candles lookback "+QString::number(limit));
        if (loadsettings("autorestart").toBool()) ui->transferLog->appendHtml("Running stop/start detect please wait.. Candles lookback "+QString::number(limit));
        if (loadsettings("enablestop").toBool()) ui->transferLog->appendHtml("Running BTC flash crash detect please wait.. Candles lookback "+QString::number(limit));
        on_actionWhitelist_triggered();
    }
    if (!blacklist.isEmpty() && loadsettings("pumpdetector").toBool()) {
        for ( const auto& i : blacklist  ) {
            int c=0;
            for ( const auto& s : serverlist  ) {
                //if (stakelist.count() < c) break;
                // QString cstake=stakelist[c];
                int pos_stake=s.indexOf("/");
                QString sstake=s.mid(pos_stake+1,s.length()-pos_stake-1);
                qDebug() << sstake << " " << stakelist << " " << c << " " << stakelist.count();
                if (sstake == i.mid(i.length()-4,4))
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
        delay(50000);
        timerdone();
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
        if (limit > 1000 && customtimeframe) ui->transferLog->appendHtml("ERROR! Custom timeframe out of scope! Reduce days<br> or use bigger timeframe.<br>");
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
    int mincandle=limit-1;
    QString btc=QString::number(btc_high_1h);
    //qDebug() << btc.mid(3,btc.length()-3);
    double percent_change_close=(next_close/btc_close*100)-100;
    //qDebug() << pair << " " << btc_close << " " << next_close << " " << percent_change_close << " " << i;
    double btc_fall=loadsettings("btc_fall").toDouble();
    if (percent_change_close < btc_fall && i==32) return true;
    int split=btc.indexOf(".");
    QString btcfraction=btc.mid(split+1,btc.length()-split-1);
    QString btcwhole=btc.mid(0,split);

    if (btcwhole.mid(btcwhole.length()-1,btcwhole.length()) == "0" && btcfraction == btcwhole && btcwhole != "0" && i==mincandle) {
        //qDebug() << btcwhole << " " << btcfraction << " " << btc << " " << btcwhole.mid(btcwhole.length()-1,btcwhole.length());
        ui->transferLog->appendHtml("<b>BTC drop comming?</b> High price is "+ btc);
    }

    return false;
}

void MainWindow::strat_command(QString command, QString param, QString get_post, QString server)
{
    botcommand=command;
    bool exclude=false;
    QString excludeservers=loadsettings("excludeservers").toString();
    if (server.indexOf("-") > 0) {
        int pos_ex=server.indexOf("-"), pos_stake=server.indexOf("/");
        exchange=server.mid(pos_ex+1,pos_stake-pos_ex-1);
        stake=server.mid(pos_stake+1,server.length()-pos_stake-1);
        server=server.mid(0,pos_ex);
        QStringList exServ=excludeservers.split(",");
        if (exServ.contains(server)) exclude=true;
    }
    if (get_post=="get") stratget=true;
    else stratget=false;
    if (!exclude) ui->transferLog->appendHtml("Running "+command+" on server "+server);
    else ui->transferLog->appendHtml("Server "+server+" is excluded");
    QString keys=loadsettings("apikey").toString();
    if (!exclude) {
        QUrl url = QUrl(QString("http://"+server+"/api/v1/"+command));
        QString arg="Basic "+keys;
        QByteArray jsonstring=param.toUtf8();
        QNetworkRequest request(url);
        manager->connectToHost(server.mid(0,server.indexOf(":")),server.mid(server.indexOf(":")+1,4).toInt());
        request.setHeader(QNetworkRequest::ContentTypeHeader,QString("application/json"));
        request.setRawHeader("accept", "application/json");
        request.setRawHeader(QByteArray("Authorization"), arg.toUtf8());
        if (get_post == "get" ) manager->get(request);
        if (get_post == "post") manager->post(request,param.toUtf8());
        delay(1000);
    }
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
    startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(mSecDay*candles);
    commandid=1;
    if (ui->seekAll->isChecked() && !searchon) {
        ui->transferLog->appendHtml("RSI search < "+QString::number(ui->rsi->value())+" - Timeframe "+ timeframe);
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

          if (!pair.isEmpty()) do_download();
          ui->pairlist->setCurrentText(pair);
          if (!ui->seekAll->isChecked()) break;
          delay(1000);
        }
        if(ui->message->isHidden()) ui->message->show();
        ui->transferLog->appendHtml("------------------------");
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
        ui->transferLog->appendHtml("Stopbuy!");
}

void MainWindow::on_actionReload_config_triggered()
{
    botstopped=false;
    commandid=2;
    blacklistdisplay="";
    isblacklist=false;
    savesettings("activeblacklist",blacklistdisplay);
    savesettings("isblacklist",isblacklist);
    for ( const auto& s : serverlist  )
        strat_command("reload_config","","post",s);
    ui->transferLog->appendHtml("Reload_config!");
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
        ui->transferLog->appendHtml("Forcesell all!");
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
    ui->transferLog->appendHtml("Status table");
}

void MainWindow::on_actionWhitelist_triggered()
{
    commandid=5;
    blacklist.clear();
    botwhitelist=loadsettings("whitelist").toStringList();
    for ( const auto& s : serverlist  )
        strat_command("whitelist","","get",s);
    ui->transferLog->appendHtml("Blacklisted ");
    if (!blacklistdisplay.isEmpty())
        ui->transferLog->appendHtml(blacklistdisplay);
    else ui->transferLog->appendHtml("None");
    QTime ct=QTime::currentTime().addMSecs(timer->remainingTime());


    if (!botwhitelist.isEmpty()) {

        for ( const auto& i : coinlist  ) {
            bool foundcoin=false;
            for ( const auto& b : botwhitelist  )
                if (i==b) foundcoin=true;
            if (!foundcoin) {
                qDebug() << "New coin " << i;
                ui->transferLog->appendHtml("New coin " + i);
            }
        }
    }
    //qDebug() << botwhitelist << " " << stake << " " << pair;

    QSettings appsettings("QTinman",appgroup);
    appsettings.beginGroup(appgroup);
    appsettings.setValue("whitelist", QVariant::fromValue(coinlist));
    appsettings.endGroup();



    if (isblacklist)
        ui->transferLog->appendHtml("Next reload "+ lastban.addSecs(loadsettings("banreload").toInt()*3600).toString()+" Next timer run "+ct.toString()+"<br>----------------------------------");
    else
        ui->transferLog->appendHtml(" Next timer run "+ct.toString()+"<br>----------------------------------");
}

void MainWindow::on_searchflatcoins_clicked()
{
    QStringList pairlists=readpairfromfile();
    double candles=0;
    timeframe = ui->timeframes->currentText();
    if (timeframe=="5m") candles=2.75;
    if (timeframe=="1h") candles=33;
    if (timeframe=="2h") candles=66;
    if (timeframe=="4h") candles=132;
    if (timeframe=="8h") candles=364;
    if (timeframe=="1d") candles=792;
    limit=33;
    startdate = QDateTime(QDate::currentDate(),QTime::currentTime()).toMSecsSinceEpoch()-(mSecDay*candles);
    commandid=1;
    searchon=true;
    ui->transferLog->appendHtml("Flat coin search - Timeframe "+ timeframe);
    ui->message->setText("Flat coin search...Please wait");
    QString tmpPair=pair;
    ui->reload->setHidden(true);
    ui->seekAll->setChecked(true);
    ui->seekAll->setText("Cancel");
    ui->timeframes->setHidden(true);
    for ( const auto& i : pairlists  ) {
        if(ui->message->isHidden())
            ui->message->show();
        else
            ui->message->hide();
        pair=i;
        if (!pair.isEmpty()) do_download();
      ui->pairlist->setCurrentText(pair);
      if (!ui->seekAll->isChecked()) break;
      delay(1000);
    }
    if(ui->message->isHidden()) ui->message->show();
    ui->transferLog->appendHtml("------------------------");
    ui->seekAll->setChecked(false);
    ui->reload->setHidden(false);
    ui->seekAll->setText("Seek all");
    ui->timeframes->setHidden(false);
    pair=tmpPair;
    ui->pairlist->setCurrentText(pair);
    ui->message->setText("Flat coin search done!");
    searchon=false;
}

QStringList MainWindow::readpairfromfile()
{
    QString content="";
    QStringList pairlists;
    QString filename="/home/john/freqdocker/busd_binance.txt" ;
    QFile file;
    file.setFileName(filename);
    if (file.error()) qDebug() << file.errorString();
    if (file.open(QIODevice::ReadOnly)) {
        QTextStream in(&file);
        content = in.readAll();
        file.close();
    }
    content.remove(",");
    content.remove("\t");
    content.remove("/");
    content.remove("\"");
    content.remove(" ");
    content.remove(" \n");
    content=content.trimmed();
    pairlists = content.split("\n");
    pairlists.sort();
    return pairlists;
}
