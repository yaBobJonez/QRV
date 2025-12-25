#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QDir>
#include "deviceModel.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void on_addNvr();
    void on_addChannel();
    void on_addCamera();
    void on_editDeviceBtn_clicked();
    void on_deleteDeviceBtn_clicked();
    void on_saveDevicesBtn_clicked();

private:
    Ui::MainWindow *ui;
    DeviceModel *model;
    QString driversDir;
};

#endif // MAINWINDOW_H
