#include "../include/nvrDialog.h"
#include "../include/driver.h"
#include "../forms/ui_deviceDialog.h"
#include <QMessageBox>
#include <QList>

NvrDialog::NvrDialog(QNetworkAccessManager *nm, const QString& driversPath, NVR *nvr, QWidget *parent)
: DeviceDialog(nm, driversPath + "/NVR", nvr, parent)
{
    setWindowTitle(tr("NVR Properties"));
}

void NvrDialog::applyChanges()
{
    bool editMode = device;
    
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

    auto driver = new Driver(nm, device, this);
    driver->authenticate([=](bool result) {
        if (!result) {
            QMessageBox::warning(this, tr("Connection error"), tr("Can't connect to device, check your credentials"));
            return;
        }
        if (editMode)
            accept();
        else driver->obtainChannels([this](jsoncons::json channels) {
            auto nvr = static_cast<NVR*>(device);
            nvr->channels.clear();
            for (const auto& channel : channels.array_range()) {
                QString name = QString::fromStdString(channel["name"].as<std::string>());
                int stream = channel["stream"].as<int>();
                QList<int> substreams;
                for (const int s : channel["substreams"].as<std::vector<int>>())
                    substreams.append(s);
                nvr->addChannel(new Channel(nvr, name, stream, substreams));
            }
            accept();
        });
    });
}
