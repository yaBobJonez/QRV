#pragma once

#include <QDialog>
#include "videoWidget.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class ViewPropertiesDialog;
}
QT_END_NAMESPACE

class ViewPropertiesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ViewPropertiesDialog(VideoWidget *videoWidget, QWidget *parent = nullptr);
    ~ViewPropertiesDialog();
    
    VideoWidget *videoWidget;

public slots:
    void on_buttonBox_accepted();

protected:
    Ui::ViewPropertiesDialog *ui;
    QStringList protocols = { "udp+tcp", "tcp", "udp" };
};
