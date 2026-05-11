#include <QMessageBox>
#include <QFile>
#include <QJsonArray>
#include "gridPager.h"
#include "viewGrid.h"
#include "pagePropertiesDialog.h"

GridPager::GridPager(QWidget *parent)
: QTabWidget(parent)
{
    setDocumentMode(true);
    setTabPosition(QTabWidget::South);
    setMovable(true);
    setUsesScrollButtons(true);
    setTabBarAutoHide(true);
}

void GridPager::load(const QString &filename)
{
    QFile file(filename);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open file for reading:" << filename;
        addPage();
        return;
    }

    QByteArray data = file.readAll();
    file.close();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (doc.isNull() || !doc.isArray()) {
        qWarning() << "Invalid JSON format.";
        addPage();
        return;
    }

    QJsonArray json = doc.array();
    for (const QJsonValueRef value : json) {
        QJsonObject page = value.toObject();
        QString name = page["name"].toString();

        const auto grid = new ViewGrid(model);
        grid->load(page);
        addPage(grid, name);

        if (name.toInt() != 0)
            ++nextAvailableIndex;
    }
}

void GridPager::save(const QString &filename) const
{
    QFile file(filename);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Could not open file for writing:" << filename;
        return;
    }

    QJsonArray json;
    for (int i = 0; i < count(); i++) {
        QJsonObject grid = static_cast<ViewGrid*>(widget(i))->save();
        grid["name"] = tabText(i);
        json.append(grid);
    }

    QJsonDocument doc(json);
    file.write(doc.toJson());
    file.close();
}

void GridPager::addPage(QWidget *grid, QString name)
{
    if (grid == nullptr)
        grid = new ViewGrid(model);
    
    if (name.isEmpty())
        name = QString::number(nextAvailableIndex++);
    
    addTab(grid, name);
}

void GridPager::detachPage()
{
    int index = currentIndex();

    if (index == -1)
        return;
    
    QWidget *page = widget(index);
    QString name = tabText(index);

    removeTab(currentIndex());
    page->setParent(nullptr);
    page->installEventFilter(this);
    page->setWindowTitle(name);
    page->setProperty("index", index);
    page->show();
}

void GridPager::editPageProperties()
{
    int index = currentIndex();

    if (index == -1)
        return;
    
    PagePropertiesDialog dlg(this, index, this);
    dlg.exec();
}

void GridPager::removePage()
{
    if (count() < 1)
        return;
    
    if (QMessageBox::question(this, tr("Confirmation"), tr("Remove current page?")) != QMessageBox::Yes)
        return;
    
    currentWidget()->deleteLater();
    removeTab(currentIndex());
}

bool GridPager::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == QEvent::Close) {
        if (auto page = qobject_cast<ViewGrid*>(obj)) {
            int index = page->property("index").toInt();
            QString name = page->windowTitle();

            insertTab(index, page, name);
            page->removeEventFilter(this);
            
            event->ignore();
            return true;
        }
    }
    return false;
}
