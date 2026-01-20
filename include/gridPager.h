#pragma once

#include <QTabWidget>

class GridPager: public QTabWidget
{
    Q_OBJECT

public:
    explicit GridPager(QWidget *parent = nullptr);

    void load(const QString& filename);
    void save(const QString &filename) const;

public slots:
    void addPage(QWidget *grid = nullptr, QString name = "");
    void detachPage();
    void editPageProperties();
    void removePage();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

    int nextAvailableIndex = 1;
};
