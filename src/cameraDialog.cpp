#include <QMessageBox>
#include "cameraDialog.h"
#include "driver.h"
#include "ui_deviceDialog.h"

CameraDialog::CameraDialog(QNetworkAccessManager *nm, const QString& driversPath, Camera *camera, QWidget *parent)
: DeviceDialog(nm, driversPath + "/camera", camera, parent)
{
    setWindowTitle(tr("Camera Properties"));
}

void CameraDialog::applyChanges()
{
    pending = std::make_unique<Camera>(
        device ? device->id : QUuid::createUuid(),
        ui->nameEdit->text().trimmed(),
        ui->ipEdit->text(),
        ui->portSpin->value(),
        ui->usernameEdit->text(),
        ui->passwordEdit->text()
    );
    
    pending->setDriver(nm, ui->driverCombo->currentText());
    pending->driver->authenticate([this](bool result) {
        if (!result) {
            QMessageBox::warning(this, tr("Connection error"), tr("Can't connect to device, check your credentials"));
            return;
        }

        if (device) {
            auto *current = static_cast<Camera*>(device);
            current->name = pending->name;
            current->ip = pending->ip;
            current->port = pending->port;
            current->username = pending->username;
            current->password = pending->password;
            current->setDriver(nm, pending->driver->name);
            current->status = tr("Online");
        } else {
            pending->status = tr("Online");
            device = pending.release();
        }

        accept();
    });
}