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

    driversDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/drivers";
    model = new DeviceModel(nm, this);

    ui->devicesTree->setModel(model);
    ui->live_devicesTree->setModel(model);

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
    NvrDialog dialog(nm, driversDir);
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
    CameraDialog dialog(nm, driversDir);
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
        NvrDialog dialog(nm, driversDir, nvr);
        dialog.exec();
    } else if (auto camera = dynamic_cast<Camera*>(selectedItem)) {
        CameraDialog dialog(nm, driversDir, camera);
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
