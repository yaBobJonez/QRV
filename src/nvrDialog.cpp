#include <QMessageBox>
#include <QList>
#include "nvrDialog.h"
#include "driver.h"
#include "ui_deviceDialog.h"

NvrDialog::NvrDialog(QNetworkAccessManager *nm, const QString& driversPath, NVR *nvr, QWidget *parent)
: DeviceDialog(nm, driversPath + "/NVR", nvr, parent)
{
    setWindowTitle(tr("NVR Properties"));
}

void NvrDialog::applyChanges()
{
    auto current = static_cast<NVR*>(device);

    pending = std::make_unique<NVR>(
        ui->nameEdit->text().trimmed(),
        ui->ipEdit->text(),
        ui->portSpin->value(),
        ui->usernameEdit->text(),
        ui->passwordEdit->text()
    );
    if (current) {
        for (const auto& channel : current->channels)
            pending->addChannel(new Channel(
                pending.get(),
                channel->id,
                channel->name,
                channel->stream,
                channel->substreams
            ));
    }

    pending->setDriver(nm, ui->driverCombo->currentText());
    pending->driver->authenticate([this, current](bool result) {
        if (!result) {
            QMessageBox::warning(this, tr("Connection error"), tr("Can't connect to device, check your credentials"));
            return;
        }

        if (current) {
            pending->driver->getStatuses([this, current](jsoncons::json statuses) {
                current->name = pending->name;
                current->ip = pending->ip;
                current->port = pending->port;
                current->username = pending->username;
                current->password = pending->password;
                current->setDriver(nm, pending->driver->name);
                current->status = tr("Online");

                for (const auto& channel : current->channels) {
                    auto stream = QString::number(channel.get()->stream).toStdString();
                    
                    if (statuses.contains(stream))
                        channel.get()->status = statuses[stream].as_bool()
                            ? tr("Online")
                            : tr("Offline");
                }

                accept();
            });
        }
        else pending->driver->obtainChannels([this](jsoncons::json channels) {            
            for (const auto& channel : channels.array_range()) {
                QUuid id = QUuid::createUuid();
                QString name = QString::fromStdString(channel["name"].as_string());
                int stream = channel["stream"].as<int>();

                QList<int> substreams;
                for (const int s : channel["substreams"].as<std::vector<int>>())
                    substreams.append(s);
                
                pending->addChannel(new Channel(pending.get(), id, name, stream, substreams));
            }

            pending->driver->getStatuses([this](jsoncons::json statuses) {
                pending->status = tr("Online");

                for (const auto& channel : pending->channels) {
                    auto stream = QString::number(channel.get()->stream).toStdString();

                    if (statuses.contains(stream))
                        channel.get()->status = statuses[stream].as_bool()
                            ? tr("Online")
                            : tr("Offline");
                }

                device = pending.release();
                accept();
            });
        });
    });
}
