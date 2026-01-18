#include "../include/viewPropertiesDialog.h"
#include "../forms/ui_viewPropertiesDialog.h"

ViewPropertiesDialog::ViewPropertiesDialog(VideoWidget *videoWidget, QWidget *parent)
: QDialog(parent)
, ui(new Ui::ViewPropertiesDialog)
, videoWidget(videoWidget)
{
    ui->setupUi(this);

    ui->transportProtocolCombo->setCurrentIndex(protocols.indexOf(videoWidget->protocols()));
    ui->latencySpin->setValue(videoWidget->latency());

    connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

ViewPropertiesDialog::~ViewPropertiesDialog()
{
    delete ui;
}

void ViewPropertiesDialog::on_buttonBox_accepted()
{
    videoWidget->setProtocols(protocols[ui->transportProtocolCombo->currentIndex()]);
    videoWidget->setLatency(ui->latencySpin->value());
}
