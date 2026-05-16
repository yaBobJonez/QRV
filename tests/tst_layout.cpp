#include <QtTest>
#include <QPushButton>
#include <QMessageBox>
#include "gridPager.h"
#include "viewGrid.h"

class LayoutTest : public QObject {
    Q_OBJECT

private slots:
    void testViewGridDefaults();
    void testViewGridLoadSaveEmpty();
    void testViewGridMergeAndSplit();
    void testGridPagerAddAndRemovePages();
    void testGridPagerDetachAndRestore();
    void testGridPagerSaveAndLoad();

private:
    static QJsonObject emptyGridJson(int rows, int columns);
};


QJsonObject LayoutTest::emptyGridJson(int rows, int columns)
{
    QJsonObject json;
    json["rows"] = rows;
    json["columns"] = columns;
    json["views"] = QJsonArray();
    return json;
}


void LayoutTest::testViewGridDefaults()
{
    ViewGrid grid(nullptr);
    QCOMPARE(grid.rowCount(), 2);
    QCOMPARE(grid.columnCount(), 2);
    QVERIFY(grid.acceptDrops());
    QCOMPARE(grid.defaultDropAction(), Qt::LinkAction);
}

void LayoutTest::testViewGridLoadSaveEmpty()
{
    ViewGrid grid(nullptr);
    grid.load(emptyGridJson(3, 4));

    QCOMPARE(grid.save()["rows"].toInt(), 3);
    QCOMPARE(grid.save()["columns"].toInt(), 4);
    QCOMPARE(grid.save()["views"].toArray().size(), 0);
}

void LayoutTest::testViewGridMergeAndSplit()
{
    ViewGrid grid(nullptr);
    grid.load(emptyGridJson(2, 2));

    grid.setRangeSelected(QTableWidgetSelectionRange(0, 0, 1, 0), true);
    QMetaObject::invokeMethod(&grid, "mergeSelectedCells", Qt::DirectConnection);

    QCOMPARE(grid.rowSpan(0, 0), 2);
    QCOMPARE(grid.columnSpan(0, 0), 1);

    grid.clearSelection();
    grid.setRangeSelected(QTableWidgetSelectionRange(0, 0, 1, 1), true);
    QMetaObject::invokeMethod(&grid, "mergeSelectedCells", Qt::DirectConnection);

    QCOMPARE(grid.rowSpan(0, 0), 2);
    QCOMPARE(grid.columnSpan(0, 0), 2);

    grid.clearSelection();
    grid.setRangeSelected(QTableWidgetSelectionRange(0, 0, 0, 0), true);
    QMetaObject::invokeMethod(&grid, "splitSelectedCells", Qt::DirectConnection);

    QCOMPARE(grid.rowSpan(0, 0), 1);
    QCOMPARE(grid.columnSpan(0, 0), 1);
}

void LayoutTest::testGridPagerAddAndRemovePages()
{
    GridPager pager;
    pager.model = nullptr;

    pager.addPage();
    pager.addPage();
    pager.addPage(new ViewGrid(nullptr), "Custom");

    QCOMPARE(pager.count(), 3);
    QCOMPARE(pager.tabText(0), "1");
    QCOMPARE(pager.tabText(1), "2");
    QCOMPARE(pager.tabText(2), "Custom");

    pager.setCurrentIndex(1);
    QTimer::singleShot(0, [](){
        for (QWidget* w : QApplication::topLevelWidgets()) {
            if (auto* mb = qobject_cast<QMessageBox*>(w)) {
                if (QAbstractButton* yes = mb->button(QMessageBox::Yes))
                    QTest::mouseClick(yes, Qt::LeftButton);
                break;
            }
        }
    });
    pager.removePage();

    QCOMPARE(pager.count(), 2);
    QCOMPARE(pager.tabText(1), "Custom");
}

void LayoutTest::testGridPagerDetachAndRestore()
{
    GridPager pager;
    pager.model = nullptr;
    pager.addPage(new ViewGrid(nullptr), "One");
    pager.addPage(new ViewGrid(nullptr), "Two");

    pager.setCurrentIndex(0);
    QWidget *page = pager.currentWidget();
    pager.detachPage();

    QCOMPARE(pager.count(), 1);
    QCOMPARE(page->parent(), nullptr);
    QCOMPARE(page->windowTitle(), "One");
    QCOMPARE(page->property("index").toInt(), 0);

    QCloseEvent event;
    QCoreApplication::sendEvent(page, &event);

    QCOMPARE(pager.count(), 2);
    QCOMPARE(pager.widget(0), page);
    QCOMPARE(pager.tabText(0), "One");
}

void LayoutTest::testGridPagerSaveAndLoad()
{
    GridPager pager;
    pager.model = nullptr;
    pager.addPage();
    pager.addPage();

    const QString fileName = QDir::tempPath() + "/qrv_layout_roundtrip.json";
    pager.save(fileName);

    GridPager other;
    other.model = nullptr;
    other.load(fileName);

    QCOMPARE(other.count(), 2);
    QCOMPARE(other.tabText(0), "1");
    QCOMPARE(other.tabText(1), "2");

    auto *grid0 = qobject_cast<ViewGrid*>(other.widget(0));
    auto *grid1 = qobject_cast<ViewGrid*>(other.widget(1));
    QCOMPARE(grid0->rowCount(), 2);
    QCOMPARE(grid0->columnCount(), 2);
    QCOMPARE(grid1->rowCount(), 2);
    QCOMPARE(grid1->columnCount(), 2);

    QFile::remove(fileName);
}


QTEST_MAIN(LayoutTest)
#include "tst_layout.moc"
