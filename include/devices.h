#pragma once

#include <QString>
#include <QList>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QUuid>
#include <vector>

class Driver;
class NVR;


class Streamable
{
public:
    explicit Streamable(
        const QUuid& id,
        const QString& name,
        NVR *parent = nullptr
    )
    : id(id), name(name), parent(parent), status(QObject::tr("Unknown")) {}
    virtual ~Streamable() = default;

    int row() const;
    
    NVR *parent;
    QUuid id;
    QString name;
    QString status;
};


class Device : public Streamable
{
public:
    explicit Device(
        const QUuid& id,
        const QString& name,
        const QString& ip,
        int port,
        const QString& username = "",
        const QString& password = ""
    )
    : Streamable(id, name)
    , ip(ip), port(port), username(username), password(password) {}

    void setDriver(QNetworkAccessManager *nm, const QString& name);
    virtual QJsonObject save() const = 0;

    std::unique_ptr<Driver> driver;
    QString ip;
    int port;
    QString username;
    QString password;
};


class Channel : public Streamable
{
public:
    explicit Channel(
        NVR *parent,
        const QUuid& id,
        const QString& name,
        int stream,
        QList<int> substreams
    )
    : Streamable(id, name, parent)
    , stream(stream), substreams(substreams) {}

    int stream;
    QList<int> substreams;
};


class NVR : public Device
{
public:
    explicit NVR(
        const QString& name,
        const QString& ip,
        int port,
        const QString& username = "",
        const QString& password = ""
    ) : Device(QUuid(), name, ip, port, username, password) {}

    static std::unique_ptr<NVR> load(QNetworkAccessManager *nm, const QJsonObject& json);
    QJsonObject save() const override;

    void addChannel(Channel *channel);

    std::vector<std::unique_ptr<Channel>> channels;
};


class Camera : public Device
{
public:
    explicit Camera(
        const QUuid& id,
        const QString& name,
        const QString& ip,
        int port,
        const QString& username = "",
        const QString& password = ""
    ) : Device(id, name, ip, port, username, password) {}

    static std::unique_ptr<Camera> load(QNetworkAccessManager *nm, const QJsonObject& json);
    QJsonObject save() const override;
};
