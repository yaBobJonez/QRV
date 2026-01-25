#include <QStandardPaths>
#include <QMessageBox>
#include <QMenu>
#include "../include/mainwindow.h"
#include "../include/nvrDialog.h"
#include "../include/cameraDialog.h"
#include "../include/channelDialog.h"
#include "../forms/ui_mainwindow.h"
#include "../include/mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , nm(new QNetworkAccessManager(this))
{
    ui->setupUi(this);

    auto addNvrAction = new QAction(tr("NVR"), ui->addMenuBtn);
    auto addChannelAction = new QAction(tr("Channel"), ui->addMenuBtn);
    auto addCameraAction = new QAction(tr("Camera"), ui->addMenuBtn);
    connect(addNvrAction, &QAction::triggered, this, &MainWindow::on_addNvr);
    connect(addChannelAction, &QAction::triggered, this, &MainWindow::on_addChannel);
    connect(addCameraAction, &QAction::triggered, this, &MainWindow::on_addCamera);

    auto addMenu = new QMenu(ui->addMenuBtn);
    addMenu->addAction(addNvrAction);
    addMenu->addAction(addChannelAction);
    addMenu->addAction(addCameraAction);
    ui->addMenuBtn->setMenu(addMenu);

    dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    model = new DeviceModel(nm, this);

    ui->devicesTree->setModel(model);
    ui->live_devicesTree->setModel(model);
    ui->live_viewPager->model = model;
    ui->live_viewPager->load(configDir + "/layout.json");

    ui->live_devicesTree->expandAll();
    connect(model, &QAbstractItemModel::rowsInserted, ui->devicesTree, [&](const QModelIndex &parent, int first, int last){
        ui->devicesTree->expandRecursively(parent); 
    });
    ui->devicesTree->expandAll();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_addNvr()
{
    NvrDialog dialog(nm, dataDir + "/drivers");
    if (dialog.exec() == QDialog::Accepted)
        model->addDevice(dialog.device);
}

void MainWindow::on_addChannel()
{
    auto index = ui->devicesTree->currentIndex();
    if (!index.isValid())
        return;
    auto selectedItem = static_cast<Streamable*>(index.internalPointer());

    if (auto nvr = dynamic_cast<NVR*>(selectedItem)) {
        ChannelDialog dialog(nm, nvr);
        if (dialog.exec() == QDialog::Accepted)
            model->addChannel(dialog.channel);
    }
}

void MainWindow::on_addCamera()
{
    CameraDialog dialog(nm, dataDir + "/drivers");
    if (dialog.exec() == QDialog::Accepted)
        model->addDevice(dialog.device);
}

void MainWindow::on_editDeviceBtn_clicked()
{
    QModelIndex index = ui->devicesTree->currentIndex();
    if (!index.isValid())
        return;
    auto selectedItem = static_cast<Streamable*>(index.internalPointer());
    
    if (auto nvr = dynamic_cast<NVR*>(selectedItem)) {
        NvrDialog dialog(nm, dataDir + "/drivers", nvr);
        dialog.exec();
    } else if (auto camera = dynamic_cast<Camera*>(selectedItem)) {
        CameraDialog dialog(nm, dataDir + "/drivers", camera);
        dialog.exec();
    } else if (auto channel = dynamic_cast<Channel*>(selectedItem)) {
        ChannelDialog dialog(nm, channel->parent, channel);
        dialog.exec();
    }
}

void MainWindow::on_deleteDeviceBtn_clicked()
{
    QModelIndex index = ui->devicesTree->currentIndex();
    if (!index.isValid())
        return;
    
    QString what = index.parent().isValid()
        ? tr("channel")
        : tr("device");
    if (QMessageBox::question(this, tr("Confirmation"), tr("Delete selected %1?").arg(what)) == QMessageBox::Yes)
        model->removeStreamable(index);
}

void MainWindow::on_saveDevicesBtn_clicked()
{
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    model->save(dataPath + "/devices.json");
}

void MainWindow::on_addPageBtn_clicked() { ui->live_viewPager->addPage(); }
void MainWindow::on_editPageBtn_clicked() { ui->live_viewPager->editPageProperties(); }
void MainWindow::on_detachPageBtn_clicked() { ui->live_viewPager->detachPage(); }
void MainWindow::on_removePageBtn_clicked() { ui->live_viewPager->removePage(); }
void MainWindow::on_savePagesBtn_clicked() { ui->live_viewPager->save(configDir + "/layout.json"); }