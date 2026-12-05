#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QtCore>
#include <QtGui>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include "settingsdialog.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

extern QString appgroup;
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    QJsonDocument ReadJson(const QString &path);
    void process_json();
    void do_download();
    void strat_command(QString command, QString param, QString get_post, QString server);
    QVariant loadsettings(QString settings);
    void savesettings(QString settings, QVariant attr);
    bool readJsonFile(QString file_path, QVariantMap& result);
    void ctrl_whitelist(QJsonValue whitelist);
    void forcebuy(QString pair, double price, QString server);
    QStringList readpairfromfile();

    ~MainWindow();

public slots:
    void replyFinished (QNetworkReply *reply);
    void refresh();
    void reload_pressed();
    void on_coffee_clicked();
    bool ispump(QJsonDocument jsonDoc);
private slots:
    void on_pairlist_activated(int index);

    void on_forwarddays_editingFinished();
    bool stopbuylogic(bool nowgreencandles, int average_percent, int downturn);
    bool blacklistcoinlogic(QString coin, bool soldbystoploss);
    void on_startdate_editingFinished();

    void on_timeframes_activated(int index);
    void delay(int msec);
    void on_rsi_calc_pressed();
    bool botMonitor(double btc_high_1h, double previous_high, double btc_close, double next_close, int i);
    bool reloadlogic(bool nowredcandles);
    void timerdone();
    void on_actionStopbuy_triggered();

    void on_actionReload_config_triggered();

    void on_actionForcesell_all_triggered();

    void on_settings_clicked();

    void on_actionList_status_triggered();

    void on_actionWhitelist_triggered();

    void on_searchflatcoins_clicked();

private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *manager;
};
#endif // MAINWINDOW_H
