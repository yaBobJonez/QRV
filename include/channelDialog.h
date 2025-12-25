#pragma once

#include <QDialog>
#include "devices.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class ChannelDialog;
}
QT_END_NAMESPACE

class ChannelDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ChannelDialog(
        NVR *nvr,
        Channel *channel = nullptr,
        QWidget *parent = nullptr
    );
    ~ChannelDialog();
    
    Channel *channel;

public slots:
    void on_buttonBox_accepted();

private:
    Ui::ChannelDialog *ui;
    NVR *nvr;
};
