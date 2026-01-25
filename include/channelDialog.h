#pragma once

#include <QDialog>
#include <QNetworkAccessManager>
#include "devices.h"
#include "driver.h"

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
        QNetworkAccessManager *nm,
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
    QNetworkAccessManager *nm;
    NVR *nvr;
};
