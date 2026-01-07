#pragma once

#include "deviceDialog.h"

class NvrDialog : public DeviceDialog
{
    Q_OBJECT

public:
    explicit NvrDialog(
        QNetworkAccessManager *nm,
        const QString& driversPath,
        NVR *nvr = nullptr,
        QWidget *parent = nullptr
    );

    void applyChanges() override;
};
