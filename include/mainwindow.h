#pragma once

#include <QMainWindow>
#include <QDir>
#include <QNetworkAccessManager>
#include "model.h"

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

    void on_addPageBtn_clicked();
    void on_editPageBtn_clicked();
    void on_detachPageBtn_clicked();
    void on_removePageBtn_clicked();
    void on_savePagesBtn_clicked();

private:
    Ui::MainWindow *ui;
    QNetworkAccessManager *nm;
    DeviceModel *model;
    QString dataDir;
    QString configDir;
};
