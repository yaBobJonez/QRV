#pragma once

#include <QDialog>
#include "../include/gridPager.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class PagePropertiesDialog;
}
QT_END_NAMESPACE

class PagePropertiesDialog : public QDialog
{
    Q_OBJECT

public:
    explicit PagePropertiesDialog(GridPager *pager, int index, QWidget *parent = nullptr);
    ~PagePropertiesDialog();

    GridPager *pager;
    int index;

public slots:
    void on_buttonBox_accepted();

protected:
    Ui::PagePropertiesDialog *ui;
};
