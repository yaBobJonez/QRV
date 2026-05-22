#include <QHeaderView>
#include <QMimeData>
#include <QMenu>
#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonArray>
#include <QApplication>
#include <QClipboard>
#include "viewPropertiesDialog.h"
#include "driver.h"
#include "viewGrid.h"

ViewGrid::ViewGrid(DeviceModel *model, QWidget *parent)
: QTableWidget(2, 2, parent)
, model(model)
{
    horizontalHeader()->setVisible(false);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    verticalHeader()->setVisible(false);
    verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setSelectionMode(QAbstractItemView::ContiguousSelection);
    setStyleSheet("QTableWidget::item { padding: 2px; }");
    
    setAcceptDrops(true);
    setDragDropMode(QAbstractItemView::DropOnly);
    setDefaultDropAction(Qt::LinkAction);

    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QTableWidget::customContextMenuRequested, this, &ViewGrid::showContextMenu);
}

void ViewGrid::load(const QJsonObject &json)
{
    setRowCount(json["rows"].toInt());
    setColumnCount(json["columns"].toInt());

    for (const QJsonValueRef value : json["views"].toArray()) {
        QJsonObject view = value.toObject();

        const auto videoWidget = new VideoWidget(model, this);
        videoWidget->load(view);
        int r = view["row"].toInt();
        int c = view["column"].toInt();
        setCellWidget(r, c, videoWidget);
    }
}

QJsonObject ViewGrid::save() const
{
    QJsonArray widgets;
    for (int r = 0; r < rowCount(); r++) {
        for (int c = 0; c < columnCount(); c++) {
            if (const auto videoWidget = dynamic_cast<VideoWidget*>(cellWidget(r, c))) {
                QJsonObject widget = videoWidget->save();
                widget["row"] = r;
                widget["column"] = c;
                widgets.append(widget);
            }
        }
    }

    QJsonObject json;
    json["rows"] = rowCount();
    json["columns"] = columnCount();
    json["views"] = widgets;
    return json;
}

void ViewGrid::showContextMenu(const QPoint &pos)
{
    QModelIndex index = indexAt(pos);

    if (!index.isValid())
        return;
    
    auto widget = cellWidget(index.row(), index.column());

    QMenu menu(this);
    if (auto videoWidget = dynamic_cast<VideoWidget*>(widget)) {
        menu.addAction(
            videoWidget->paused() ? tr("Unpause") : tr("Pause"),
            [videoWidget]() { videoWidget->setPaused(!videoWidget->paused()); }
        );
        menu.addAction(tr("Restart"), [this, videoWidget]() { videoWidget->restart(); });
        menu.addSeparator();
        menu.addAction(tr("Properties"), [this, videoWidget]() { editVideoProperties(videoWidget); });
        menu.addAction(tr("Remove"), this, &ViewGrid::removeVideoWidgets);
        menu.addSeparator();
        menu.addAction(tr("Copy"), this, &ViewGrid::copySelectedVideo);
        menu.addAction(tr("Cut"), this, &ViewGrid::cutSelectedVideo);
    }
    menu.addAction(tr("Paste"), this, &ViewGrid::pasteVideo);
    menu.addSeparator();
    menu.addAction(tr("Merge"), this, &ViewGrid::mergeSelectedCells);
    menu.addAction(tr("Split"), this, &ViewGrid::splitSelectedCells);
    menu.exec(viewport()->mapToGlobal(pos));
}

void ViewGrid::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasFormat("application/vnd.qrv.device-uuid"))
        event->acceptProposedAction();
    else event->ignore();
}

void ViewGrid::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasFormat("application/vnd.qrv.device-uuid"))
        event->acceptProposedAction();
    else event->ignore();
}

void ViewGrid::dropEvent(QDropEvent *event)
{
    QModelIndex index = indexAt(event->position().toPoint());

    if (!index.isValid())
        return;
    
    int row = index.row();
    int column = index.column();

    QByteArray encoded = event->mimeData()->data("application/vnd.qrv.device-uuid");
    auto id = QUuid::fromRfc4122(encoded);

    if (cellWidget(row, column) == nullptr)
        setCellWidget(row, column, new VideoWidget(model, this));
    auto videoWidget = static_cast<VideoWidget*>(cellWidget(row, column));
    videoWidget->setStreamable(id);
    videoWidget->play();

    event->acceptProposedAction();
}

void ViewGrid::keyPressEvent(QKeyEvent *event)
{
    if (event->matches(QKeySequence::Copy))
        copySelectedVideo();
    else if (event->matches(QKeySequence::Cut))
        cutSelectedVideo();
    else if (event->matches(QKeySequence::Paste))
        pasteVideo();
    else if (event->matches(QKeySequence::Delete))
        removeVideoWidgets();
    else QTableWidget::keyPressEvent(event);
}

void ViewGrid::showEvent(QShowEvent *event)
{
    for (int r = 0; r < rowCount(); r++) {
        for (int c = 0; c < columnCount(); c++) {
            auto videoWidget = dynamic_cast<VideoWidget*>(cellWidget(r, c));
            if (!videoWidget)
                continue;
            videoWidget->setPaused(false);
        }
    }
}

void ViewGrid::hideEvent(QHideEvent *event)
{
    for (int r = 0; r < rowCount(); r++) {
        for (int c = 0; c < columnCount(); c++) {
            auto videoWidget = dynamic_cast<VideoWidget*>(cellWidget(r, c));
            if (!videoWidget)
                continue;
            videoWidget->setPaused(true);
        }
    }
}

void ViewGrid::editVideoProperties(VideoWidget *videoWidget)
{
    ViewPropertiesDialog dlg(videoWidget, this);
    if (dlg.exec() == QDialog::Accepted)
        videoWidget->restart();
}

void ViewGrid::removeVideoWidgets()
{
    bool empty = true;
    for (const auto& index : selectedIndexes())
        if (cellWidget(index.row(), index.column())) {
            empty = false;
            break;
        }
    if (empty) return;

    if (QMessageBox::question(this, tr("Confirmation"), tr("Remove selected view(s)?")) != QMessageBox::Yes)
        return;
    
    for (const auto& index : selectedIndexes()) {
        const int r = index.row();
        const int c = index.column();
        removeCellWidget(r, c);
    }
}

void ViewGrid::mergeSelectedCells()
{
    if (selectedRanges().empty())
        return;

    auto range = selectedRanges()[0];
    for (size_t r = range.topRow(); r <= range.bottomRow(); r++) {
        for (size_t c = range.leftColumn(); c <= range.rightColumn(); c++) {
            if (r == range.topRow() && c == range.leftColumn())
                continue;
            
            removeCellWidget(r, c);
            if (rowSpan(r, c) > 1 || columnSpan(r, c) > 1)
                setSpan(r, c, 1, 1);
        }
    }
    setSpan(range.topRow(), range.leftColumn(), range.rowCount(), range.columnCount());
    updateGeometries();
}

void ViewGrid::splitSelectedCells()
{
    for (const auto& index : selectedIndexes()) {
        const int r = index.row();
        const int c = index.column();

        if (rowSpan(r, c) > 1 || columnSpan(r, c) > 1)
            setSpan(r, c, 1, 1);
    }
    updateGeometries();
}

void ViewGrid::copySelectedVideo()
{
    if (selectedIndexes().size() != 1)
        return;

    QModelIndex index = selectedIndexes()[0];

    if (!index.isValid())
        return;
    
    auto widget = cellWidget(index.row(), index.column());
    if (auto videoWidget = dynamic_cast<VideoWidget*>(widget)) {
        QJsonDocument doc(videoWidget->save());

        QMimeData *mime = new QMimeData;
        mime->setData("application/vnd.qrv.device", doc.toJson());
        QApplication::clipboard()->setMimeData(mime);
    }
}

void ViewGrid::cutSelectedVideo()
{
    QModelIndex index = selectedIndexes()[0];
    copySelectedVideo();
    removeCellWidget(index.row(), index.column());
}

void ViewGrid::pasteVideo()
{
    const QMimeData *mime = QApplication::clipboard()->mimeData();

    if (!mime->hasFormat("application/vnd.qrv.device"))
        return;
    
    QJsonDocument doc = QJsonDocument::fromJson(mime->data("application/vnd.qrv.device"));

    for (const auto& index : selectedIndexes()) {
        const int r = index.row();
        const int c = index.column();
        
        const auto videoWidget = new VideoWidget(model, this);
        videoWidget->load(doc.object());
        setCellWidget(r, c, videoWidget);
        videoWidget->restart();
    }
}