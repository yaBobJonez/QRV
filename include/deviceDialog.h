#pragma once

#include <QDialog>
#include <QDir>
#include "devices.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class DeviceDialog;
}
QT_END_NAMESPACE

class DeviceDialog : public QDialog
{
    Q_OBJECT

public:
    explicit DeviceDialog(
        const QString& driversPath,
        Device *device = nullptr,
        QWidget *parent = nullptr
    );
    ~DeviceDialog();
    
    Device *device;

public slots:
    void on_driversRefreshBtn_clicked();
    void on_driversDirectoryBtn_clicked();
    void on_buttonBox_accepted();

protected:
    virtual bool applyChanges() = 0;

    Ui::DeviceDialog *ui;
    QDir driversDir;
};
