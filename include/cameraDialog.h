#pragma once

#include "deviceDialog.h"

class CameraDialog : public DeviceDialog
{
    Q_OBJECT

public:
    explicit CameraDialog(
        QNetworkAccessManager *nm,
        const QString& driversPath,
        Camera *camera = nullptr,
        QWidget *parent = nullptr
    );

    void applyChanges() override;

protected:
    std::unique_ptr<Camera> pending;
};
