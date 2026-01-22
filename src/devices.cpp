#include <QJsonArray>
#include <QJsonValue>
#include "../include/devices.h"
#include "../include/driver.h"

int Streamable::row() const
{
    if (parent == nullptr)
        return 0;
    for (size_t i = 0; i < parent->channels.size(); i++)
        if (parent->channels[i].get() == this)
            return i;
    Q_ASSERT(false); // Should never happen
    return -1;
}

void Device::setDriver(QNetworkAccessManager *nm, const QString& name)
{
    this->driver = std::make_unique<Driver>(nm, name, this);
}

std::unique_ptr<NVR> NVR::load(QNetworkAccessManager *nm, const QJsonObject &json)
{
    QString name = json["name"].toString();
    QString driver = json["driver"].toString();
    QString ip = json["ip"].toString();
    int port = json["port"].toInt();
    QString username = json["username"].toString();
    QString password = json["password"].toString();

    auto nvr = std::make_unique<NVR>(name, ip, port, username, password);
    nvr->setDriver(nm, driver);

    QJsonArray channels = json["channels"].toArray();
    for (const QJsonValue& channelJson : channels) {
        QUuid id = QUuid(channelJson["id"].toStringView());
        QString name = channelJson["name"].toString();
        int stream = channelJson["stream"].toInt();

        QList<int> substreams;
        for (const QJsonValue& sub : channelJson["substreams"].toArray())
            substreams.append(sub.toInt());

        nvr->addChannel(new Channel(nvr.get(), id, name, stream, substreams));
    }

    nvr->driver->getStatuses([nvr = nvr.get()](jsoncons::json statuses) {
        nvr->status = statuses.empty()
            ? QObject::tr("Offline")
            : QObject::tr("Online");

        for (const auto& channel : nvr->channels) {
            auto stream = QString::number(channel.get()->stream).toStdString();
            if (statuses.contains(stream))
                channel.get()->status = statuses[stream].as_bool()
                    ? QObject::tr("Online")
                    : QObject::tr("Offline");
        }
    });

    return nvr;
}

QJsonObject NVR::save() const
{
    QJsonObject json;
    json["type"] = "NVR";
    json["name"] = name;
    json["driver"] = driver.get()->name;
    json["ip"] = ip;
    json["port"] = port;
    json["username"] = username;
    json["password"] = password;

    QJsonArray channelsArray;
    for (const auto& channel : channels) {
        QJsonObject channelJson;
        channelJson["id"] = channel->id.toString();
        channelJson["name"] = channel->name;
        channelJson["stream"] = channel->stream;

        QJsonArray substreamsArray;
        for (int sub : channel->substreams)
            substreamsArray.append(sub);
        channelJson["substreams"] = substreamsArray;

        channelsArray.append(channelJson);
    }
    json["channels"] = channelsArray;

    return json;
}

void NVR::addChannel(Channel *channel)
{
    channels.push_back(std::unique_ptr<Channel>(channel));
}

std::unique_ptr<Camera> Camera::load(QNetworkAccessManager *nm, const QJsonObject &json)
{
    QUuid id = QUuid(json["id"].toStringView());
    QString name = json["name"].toString();
    QString driver = json["driver"].toString();
    QString ip = json["ip"].toString();
    int port = json["port"].toInt();
    QString username = json["username"].toString();
    QString password = json["password"].toString();
    
    auto camera = std::make_unique<Camera>(id, name, ip, port, username, password);
    camera->setDriver(nm, driver);

    camera->driver->getStatus(-1, [camera = camera.get()](std::optional<bool> status) {
        if (status)
            camera->status = *status ? QObject::tr("Online") : QObject::tr("Offline");
    });

    return camera;
}

QJsonObject Camera::save() const
{
    QJsonObject json;
    json["type"] = "Camera";
    json["id"] = id.toString();
    json["name"] = name;
    json["driver"] = driver.get()->name;
    json["ip"] = ip;
    json["port"] = port;
    json["username"] = username;
    json["password"] = password;
    return json;
}
