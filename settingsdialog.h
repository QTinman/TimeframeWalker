#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QtCore>


namespace Ui {
class settingsDialog;
}

class settingsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit settingsDialog(QWidget *parent = nullptr);
    ~settingsDialog();

private slots:
    void on_buttonBox_accepted();

    void on_autofillservers_triggered(QAction *arg1);

    void on_autofillservers_clicked();

private:
    Ui::settingsDialog *ui;
    QVariant loadsettings(QString settings);
    void savesettings(QString settings, QVariant attr);

};

#endif // SETTINGSDIALOG_H
