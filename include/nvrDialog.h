#include "deviceDialog.h"

class NvrDialog : public DeviceDialog
{
    Q_OBJECT

public:
    explicit NvrDialog(
        const QString& driversPath,
        NVR *nvr = nullptr,
        QWidget *parent = nullptr
    );

    bool applyChanges() override;
};
