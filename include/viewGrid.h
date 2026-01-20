#pragma once

#include <QTableWidget>
#include <QDragEnterEvent>
#include "../include/videoWidget.h"

class ViewGrid: public QTableWidget
{
    Q_OBJECT

public:
    explicit ViewGrid(QWidget *parent = nullptr);

    static ViewGrid* load(const QJsonObject& json);
    QJsonObject save() const;
    
protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

    void keyPressEvent(QKeyEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

protected slots:
    void showContextMenu(const QPoint &pos);

    void editVideoProperties(VideoWidget *videoWidget);
    void removeVideoWidgets();
    void mergeSelectedCells();
    void splitSelectedCells();

    void copySelectedVideo();
    void cutSelectedVideo();
    void pasteVideo();
};
