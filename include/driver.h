#pragma once

#include <jsoncons/json.hpp>
#include <toml++/toml.hpp>
#include <QStringView>
#include <QRestAccessManager>
#include "devices.h"

class Driver
{
public:
    explicit Driver(QNetworkAccessManager *nm, QString name, Device *device);

    void authenticate(std::function<void(bool)> callback);
    void obtainChannels(std::function<void(jsoncons::json)> callback);
    void getStatuses(std::function<void(jsoncons::json)> callback);
    void getStatus(int stream, std::function<void(std::optional<bool>)> callback);

    QString getLiveUrl(int stream, int substream);
    QString getPlaybackUrl(int stream, int substream);
    QString getTimestampFormat();

    QString name;

protected:
    QRestAccessManager nm;
    Device *device;
    toml::table file;

    void request(
        const std::string& section,
        std::function<void(jsoncons::json)> callback,
        int stream = 0
    );

    static jsoncons::json xmlToJson(const QString& data);

private:
    QString resolve(const QString& string, int stream) const;
    QString getCreds() const;
    
    static jsoncons::json infer(const QStringView& value);
    static std::string str(const QStringView& value);
};
