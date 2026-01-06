#include <QMessageBox>
#include <QRegularExpressionValidator>
#include "../include/channelDialog.h"
#include "../include/driver.h"
#include "../forms/ui_channelDialog.h"

ChannelDialog::ChannelDialog(QNetworkAccessManager *nm, NVR *nvr, Channel *channel, QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::ChannelDialog)
    , nm(nm), channel(channel), nvr(nvr)
{
    ui->setupUi(this);

    QRegularExpression csiv("^\\d+(,\\s*\\d+)*$");
    ui->substreamsEdit->setValidator(new QRegularExpressionValidator(csiv, ui->substreamsEdit));
    
    if (channel) {
        QStringList subs;
        for (const int s : channel->substreams)
            subs.append(QString::number(s));

        ui->nameEdit->setText(channel->name);
        ui->streamsSpin->setValue(channel->stream);
        ui->substreamsEdit->setText(subs.join(", "));
    }
    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

ChannelDialog::~ChannelDialog()
{
    delete ui;
}

void ChannelDialog::on_buttonBox_accepted()
{
    if (ui->nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, tr("Invalid input"), tr("Stream name must not be blank."));
        return;
    }
    if (!ui->substreamsEdit->hasAcceptableInput()) {
        QMessageBox::warning(this, tr("Invalid input"), tr("Enter a comma-separated list of substreams."));
        return;
    }

    QList<int> subs;
    for (const QString& s : ui->substreamsEdit->text().split(","))
        subs.append(s.trimmed().toInt());

    if (!channel) {
        channel = new Channel(
            nvr,
            ui->nameEdit->text().trimmed(),
            ui->streamsSpin->value(),
            subs
        );
    } else {
        channel->name = ui->nameEdit->text().trimmed();
        channel->stream = ui->streamsSpin->value();
        channel->substreams = subs;
    }

    auto driver = new Driver(nm, nvr, this);
    driver->getStatus(channel->stream, [this](std::optional<bool> status) {
        if (!status) {
            QMessageBox::warning(this, tr("Connection error"), tr("Selected stream not found in NVR"));
            return;
        }
        
        channel->status = *status ? tr("Online") : tr("Offline");
        accept();
    });
}