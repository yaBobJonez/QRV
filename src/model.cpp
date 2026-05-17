#include <QFile>
#include <QIcon>
#include <QJsonArray>
#include <QStandardPaths>
#include "model.h"
#include "driver.h"

DeviceModel::DeviceModel(QNetworkAccessManager *nm, QObject *parent)
: nm(nm), QAbstractItemModel(parent)
{
    QString dataPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    load(dataPath + "/devices.json");
}

int DeviceModel::rowCount(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return devices.size();
    
    auto streamable = static_cast<Streamable*>(parent.internalPointer());
    if (auto nvr = dynamic_cast<NVR*>(streamable))
        return nvr->channels.size();
    
    return 0;
}

int DeviceModel::columnCount(const QModelIndex &parent) const
{
    return 3;
}

QVariant DeviceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return {};

    if (role == Qt::DisplayRole) {
        if (index.parent().isValid()) {
            auto channel = static_cast<Channel*>(index.internalPointer());
            switch (index.column()) {
                case 0: return channel->name;
                case 1: return channel->stream;
                case 2: return channel->status;
            }
        } else {
            auto device = static_cast<Device*>(index.internalPointer());
            switch (index.column()) {
                case 0: return device->name;
                case 1: return device->driver.get()->name;
                case 2: return device->status;
            }
        }
    } else if (role == Qt::DecorationRole && index.column() == 2) {
        auto status = static_cast<Streamable*>(index.internalPointer())->status;
        if (status == tr("Online")) return QIcon(":/status/online.png");
        if (status == tr("Offline")) return QIcon(":/status/offline.png");
        else return QIcon(":/status/unknown.png");
    }

    return {};
}

QVariant DeviceModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        switch (section) {
            case 0: return tr("Name");
            case 1: return tr("Device");
            case 2: return tr("Status");
        }
    }
    return {};
}

QModelIndex DeviceModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return {};

    auto child = static_cast<Streamable*>(index.internalPointer());
    NVR *parent = child->parent;

    if (parent)
        for (size_t i = 0; i < devices.size(); i++)
            if (devices[i].get() == parent)
                return createIndex(i, 0, parent);
    return {};
}

QModelIndex DeviceModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return {};
    
    if (!parent.isValid())
        return createIndex(row, column, devices[row].get());

    auto nvr = static_cast<NVR*>(parent.internalPointer());
    return createIndex(row, column, nvr->channels[row].get());
}

Qt::ItemFlags DeviceModel::flags(const QModelIndex &index) const
{
    return QAbstractItemModel::flags(index) | Qt::ItemIsDragEnabled;
}

QStringList DeviceModel::mimeTypes() const
{
    return {"application/vnd.qrv.device-uuid"};
}

QMimeData *DeviceModel::mimeData(const QModelIndexList &indexes) const
{
    auto mimeData = new QMimeData();

    if (indexes.size() != columnCount() || !indexes[0].isValid())
        return mimeData;
    
    auto streamable = static_cast<Streamable*>(indexes[0].internalPointer());

    if (dynamic_cast<NVR*>(streamable) == nullptr)
        mimeData->setData("application/vnd.qrv.device-uuid", streamable->id.toRfc4122());
    return mimeData;
}

void DeviceModel::load(const QString &filename)
{
    QFile file(filename);

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Could not open file for reading:" << filename;
        return;
    }

    QByteArray data = file.readAll();
    file.close();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (doc.isNull() || !doc.isArray()) {
        qWarning() << "Invalid JSON format.";
        return;
    }

    QJsonArray deviceArray = doc.array();
    for (const QJsonValue& value : deviceArray) {
        if (!value.isObject())
            continue;
        
        QJsonObject deviceJson = value.toObject();
        QString type = deviceJson["type"].toString();
        
        if (type == "NVR") {
            auto nvr = NVR::load(nm, deviceJson);
            for (const auto& channel : nvr->channels)
                byId[channel->id] = channel.get();
            devices.push_back(std::move(nvr));
        }
        else if (type == "Camera") {
            auto camera = Camera::load(nm, deviceJson);
            byId[camera->id] = camera.get();
            devices.push_back(std::move(camera));
        }
    }

    beginResetModel();
    endResetModel();
}

void DeviceModel::save(const QString &filename)
{
    QFile file(filename);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Could not open file for writing:" << filename;
        return;
    }

    QJsonArray deviceArray;
    for (const auto& device : devices) {
        QJsonObject deviceJson = device->save();
        deviceArray.append(deviceJson);
    }

    QJsonDocument doc(deviceArray);
    file.write(doc.toJson());
    file.close();
}

void DeviceModel::addDevice(Device *device)
{
    beginInsertRows(QModelIndex(), devices.size(), devices.size());

    devices.push_back(std::unique_ptr<Device>(device));
    byId[device->id] = device;

    if (auto nvr = dynamic_cast<NVR*>(device)) {
        for (const auto& channel : nvr->channels)
            byId[channel->id] = channel.get();
    }
    
    endInsertRows();
}

void DeviceModel::addChannel(Channel *channel)
{
    NVR* nvr = dynamic_cast<NVR*>(channel->parent);

    if (!nvr)
        return;

    int parentRow = -1;
    for (size_t i = 0; i < devices.size(); i++) {
        if (devices[i].get() == nvr) {
            parentRow = i;
            break;
        }
    }
    QModelIndex parentIndex = index(parentRow, 0, {});
    size_t row = nvr->channels.size();

    beginInsertRows(parentIndex, row, row);

    nvr->addChannel(channel);
    byId[channel->id] = channel;
    
    endInsertRows();
}

void DeviceModel::removeStreamable(const QModelIndex &index)
{
    int row = index.row();
    auto streamable = static_cast<Streamable*>(index.internalPointer());
    
    beginRemoveRows(index.parent(), row, row);

    if (index.parent().isValid()) {
        auto nvr = static_cast<NVR*>(index.parent().internalPointer());
        nvr->channels.erase(nvr->channels.begin() + row);
    } else
        devices.erase(devices.begin() + row);
    byId.remove(streamable->id);
    
    endRemoveRows();
}
