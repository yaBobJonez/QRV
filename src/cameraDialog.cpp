#include "../include/cameraDialog.h"
#include "../include/driver.h"
#include "../forms/ui_deviceDialog.h"
#include <QMessageBox>

CameraDialog::CameraDialog(QNetworkAccessManager *nm, const QString& driversPath, Camera *camera, QWidget *parent)
: DeviceDialog(nm, driversPath + "/camera", camera, parent)
{
    setWindowTitle(tr("Camera Properties"));
}

void CameraDialog::applyChanges()
{
    if (!device) {
        device = new Camera(
            QUuid::createUuid(),
            ui->nameEdit->text().trimmed(),
            ui->ipEdit->text(),
            ui->portSpin->value(),
            ui->usernameEdit->text(),
            ui->passwordEdit->text()
        );
    }

    device->setDriver(nm, ui->driverCombo->currentText());
    device->driver->authenticate([this](bool result) {
        if (!result) {
            QMessageBox::warning(this, tr("Connection error"), tr("Can't connect to device, check your credentials"));
            return;
        }

        device->status = tr("Online");
        accept();
    });
}