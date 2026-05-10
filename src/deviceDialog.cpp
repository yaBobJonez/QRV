#include <QDesktopServices>
#include <QMessageBox>
#include <QHostAddress>
#include "../include/deviceDialog.h"
#include "../include/devices.h"
#include "../include/driver.h"
#include "../forms/ui_deviceDialog.h"

DeviceDialog::DeviceDialog(QNetworkAccessManager *nm, const QString& driversPath, Device *device, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::DeviceDialog)
    , nm(nm), driversDir(driversPath, "*.toml"), device(device)
{
    ui->setupUi(this);
#ifdef PRIVACY_MASKS
    ui->ipEdit->setEchoMode(QLineEdit::Password);
#endif
    
    on_driversRefreshBtn_clicked();
    if (device) {
        ui->nameEdit->setText(device->name);
        ui->driverCombo->setCurrentText(device->driver.get()->name);
        ui->ipEdit->setText(device->ip);
        ui->portSpin->setValue(device->port);
        ui->usernameEdit->setText(device->username);
        ui->passwordEdit->setText(device->password);
    }
}

DeviceDialog::~DeviceDialog()
{
    delete ui;
}

void DeviceDialog::on_driversRefreshBtn_clicked()
{
    ui->driverCombo->clear();
    for (const auto& file : driversDir.entryInfoList(QDir::Files)) {
        ui->driverCombo->addItem(file.baseName());
    }
}

void DeviceDialog::on_driversDirectoryBtn_clicked()
{
    QUrl url = QUrl::fromLocalFile(driversDir.absolutePath());
    QDesktopServices::openUrl(url);
}

void DeviceDialog::on_buttonBox_accepted()
{
    if (ui->nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, tr("Invalid input"), tr("Device name must not be blank."));
        return;
    }
    if (ui->driverCombo->currentText().isEmpty()) {
        QMessageBox::warning(this, tr("Invalid input"), tr("Select or add device driver."));
        return;
    }
    if (QHostAddress(ui->ipEdit->text()).isNull()) {
        QMessageBox::warning(this, tr("Invalid input"), tr("IP address is incorrect."));
        return;
    }
    
    if (device) {
        device->name = ui->nameEdit->text().trimmed();
        device->ip = ui->ipEdit->text().trimmed();
        device->port = ui->portSpin->value();
        device->username = ui->usernameEdit->text();
        device->password = ui->passwordEdit->text();
    }

    applyChanges();
}
