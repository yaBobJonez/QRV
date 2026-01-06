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

std::unique_ptr<NVR> NVR::load(const QJsonObject &json)
{
    QString name = json["name"].toString();
    QString driver = json["driver"].toString();
    QString ip = json["ip"].toString();
    int port = json["port"].toInt();
    QString username = json["username"].toString();
    QString password = json["password"].toString();

    auto nvr = std::make_unique<NVR>(name, driver, ip, port, username, password);

    QJsonArray channels = json["channels"].toArray();
    for (const QJsonValue& channelJson : channels) {
        QString name = channelJson["name"].toString();
        int stream = channelJson["stream"].toInt();

        QList<int> substreams;
        for (const QJsonValue& sub : channelJson["substreams"].toArray())
            substreams.append(sub.toInt());

        nvr->addChannel(new Channel(nvr.get(), name, stream, substreams));
    }

    return nvr;
}

QJsonObject NVR::save() const
{
    QJsonObject json;
    json["type"] = "NVR";
    json["name"] = name;
    json["driver"] = driver;
    json["ip"] = ip;
    json["port"] = port;
    json["username"] = username;
    json["password"] = password;

    QJsonArray channelsArray;
    for (const auto& channel : channels) {
        QJsonObject channelJson;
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

std::unique_ptr<Camera> Camera::load(const QJsonObject &json)
{
    QString name = json["name"].toString();
    QString driver = json["driver"].toString();
    QString ip = json["ip"].toString();
    int port = json["port"].toInt();
    QString username = json["username"].toString();
    QString password = json["password"].toString();
    return std::make_unique<Camera>(name, driver, ip, port, username, password);
}

QJsonObject Camera::save() const
{
    QJsonObject json;
    json["type"] = "Camera";
    json["name"] = name;
    json["driver"] = driver;
    json["ip"] = ip;
    json["port"] = port;
    json["username"] = username;
    json["password"] = password;
    return json;
}
