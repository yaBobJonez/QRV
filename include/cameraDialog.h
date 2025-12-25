#include "deviceDialog.h"

class CameraDialog : public DeviceDialog
{
    Q_OBJECT

public:
    explicit CameraDialog(
        const QString& driversPath,
        Camera *camera = nullptr,
        QWidget *parent = nullptr
    );

    bool applyChanges() override;
};
