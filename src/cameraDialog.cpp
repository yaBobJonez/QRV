#include "../include/cameraDialog.h"
#include "../forms/ui_deviceDialog.h"

CameraDialog::CameraDialog(const QString& driversPath, Camera *camera, QWidget *parent)
: DeviceDialog(driversPath + "/camera", camera, parent)
{
    setWindowTitle(tr("Camera Properties"));
}

bool CameraDialog::applyChanges()
{
    if (!device) {
        device = new NVR(
            ui->nameEdit->text().trimmed(),
            ui->driverCombo->currentText(),
            ui->ipEdit->text(),
            ui->portSpin->value(),
            ui->usernameEdit->text(),
            ui->passwordEdit->text()
        );
    }
    
    return true;
}