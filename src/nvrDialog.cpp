#include "../include/nvrDialog.h"
#include "../forms/ui_deviceDialog.h"

NvrDialog::NvrDialog(const QString& driversPath, NVR *nvr, QWidget *parent)
: DeviceDialog(driversPath + "/NVR", nvr, parent)
{
    setWindowTitle(tr("NVR Properties"));
}

bool NvrDialog::applyChanges()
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
