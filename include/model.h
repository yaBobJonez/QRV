#pragma once

#include <QAbstractItemModel>
#include <vector>
#include "devices.h"

class DeviceModel: public QAbstractItemModel
{
    Q_OBJECT

public:
    explicit DeviceModel(QNetworkAccessManager *nm, QObject *parent = nullptr);
    ~DeviceModel() override = default;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;

    void load(const QString& filename);
    void save(const QString& filename);

    void addDevice(Device *device);
    void addChannel(Channel *channel);
    void removeStreamable(const QModelIndex& index);

private:
    std::vector<std::unique_ptr<Device>> devices;
    QNetworkAccessManager *nm;
};
