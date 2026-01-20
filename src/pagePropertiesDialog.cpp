#include "../include/pagePropertiesDialog.h"
#include "../forms/ui_pagePropertiesDialog.h"
#include "../include/viewGrid.h"

PagePropertiesDialog::PagePropertiesDialog(GridPager *pager, int index, QWidget *parent)
: QDialog(parent)
, ui(new Ui::PagePropertiesDialog)
, pager(pager), index(index)
{
    ui->setupUi(this);

    auto grid = static_cast<ViewGrid*>(pager->widget(index));
    ui->nameEdit->setText(pager->tabText(index));
    ui->rowsSpin->setValue(grid->rowCount());
    ui->columnsSpin->setValue(grid->columnCount());
}

PagePropertiesDialog::~PagePropertiesDialog()
{
    delete ui;
}

void PagePropertiesDialog::on_buttonBox_accepted()
{
    auto grid = static_cast<ViewGrid*>(pager->widget(index));
    pager->setTabText(index, ui->nameEdit->text());
    grid->setRowCount(ui->rowsSpin->value());
    grid->setColumnCount(ui->columnsSpin->value());
    accept();
}
