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
            ui->ipEdit->text(),
            ui->portSpin->value(),
            ui->usernameEdit->text(),
            ui->passwordEdit->text()
        );
    }

    device->setDriver(nm, ui->driverCombo->currentText());
    device->driver->authenticate([this, editMode](bool result) {
        if (!result) {
            QMessageBox::warning(this, tr("Connection error"), tr("Can't connect to device, check your credentials"));
            return;
        }

        auto nvr = static_cast<NVR*>(device);
        nvr->status = tr("Online");

        if (editMode) {
            device->driver->getStatuses([this, nvr](jsoncons::json statuses) {
                for (const auto& channel : nvr->channels) {
                    auto stream = QString::number(channel.get()->stream).toStdString();
                    if (statuses.contains(stream))
                        channel.get()->status = statuses[stream].as_bool()
                            ? tr("Online")
                            : tr("Offline");
                }
                
                accept();
            });
        }
        else device->driver->obtainChannels([this, nvr](jsoncons::json channels) {
            nvr->channels.clear();
            
            for (const auto& channel : channels.array_range()) {
                QUuid id = QUuid(channel["id"].as_string());
                QString name = QString::fromStdString(channel["name"].as_string());
                int stream = channel["stream"].as<int>();
                QList<int> substreams;
                for (const int s : channel["substreams"].as<std::vector<int>>())
                    substreams.append(s);
                nvr->addChannel(new Channel(nvr, id, name, stream, substreams));
            }

            device->driver->getStatuses([this, nvr](jsoncons::json statuses) {
                for (const auto& channel : nvr->channels) {
                    auto stream = QString::number(channel.get()->stream).toStdString();
                    if (statuses.contains(stream))
                        channel.get()->status = statuses[stream].as_bool()
                            ? tr("Online")
                            : tr("Offline");
                }
                
                accept();
            });
        });
    });
}
