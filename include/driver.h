#include <jsoncons/json.hpp>
#include <toml++/toml.hpp>
#include <QStringView>
#include <QRestAccessManager>

#include "devices.h"

class Driver : public QObject
{
    Q_OBJECT

public:
    explicit Driver(QNetworkAccessManager *nm, Device *device, QObject *parent = nullptr);

    void authenticate(std::function<void(bool)> callback);
    void obtainChannels(std::function<void(jsoncons::json)> callback);

protected:
    QRestAccessManager nm;
    Device *device;
    toml::table file;

    void request(const std::string& section, std::function<void(jsoncons::json)> callback);

    static jsoncons::json xmlToJson(const QString& data);

private:
    QString resolve(const QString& string) const;
    QString getCreds() const;
    
    static jsoncons::json infer(const QStringView& value);
    static std::string str(const QStringView& value);
};