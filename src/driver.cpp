#include <jsoncons_ext/jmespath/jmespath.hpp>
#include <QStack>
#include <QDir>
#include <QByteArray>
#include <QRestReply>
#include <QUrlQuery>
#include <QXmlStreamReader>
#include <QStandardPaths>
#include <QMessageBox>
#include "driver.h"

Driver::Driver(QNetworkAccessManager *nm, QString name, Device *device)
: nm(nm), name(name), device(device)
{
    QString driversDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/drivers";
    if (dynamic_cast<NVR*>(device))
        driversDir.append("/NVR");
    else
        driversDir.append("/camera");
    
    const auto driverFilename = QDir(driversDir).absoluteFilePath(name + ".toml").toStdString();
    try {
        file = toml::parse_file(driverFilename);
    } catch (const toml::parse_error& err) {
        toml::source_position pos = err.source().begin;
        auto message = QObject::tr("In %1:\n[line %2, column %3] %4")
            .arg(driverFilename)
            .arg(pos.line)
            .arg(pos.column)
            .arg(err.description());
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), message);
    }
}

void Driver::authenticate(std::function<void(bool)> callback)
{
    if (!file.at_path("session.verify").is_table()) {
        callback(true);
        return;
    }

    nm.networkAccessManager()->clearAccessCache();
    request("session.verify", [callback](jsoncons::json reply) {
        if (!reply.is_bool()) {
            QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("session.verify must return bool reply"));
            return;
        }

        callback(reply.as_bool());
    });
}

void Driver::obtainChannels(std::function<void(jsoncons::json)> callback)
{
    if (!file.at_path("channels.list").is_table()) {
        callback(jsoncons::json(jsoncons::json_array_arg));
        return;
    }

    request("channels.list", [callback](jsoncons::json reply) {
        if (!reply.is_array()) {
            QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("channels.list must return array"));
            return;
        }
        
        size_t i = 1;
        for (auto& channel : reply.array_range()) {
            if (!channel.is_object()) {
                QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("channels.list[%1] must be object").arg(i));
                return;
            }

            if (!channel["name"].is_string())
                channel["name"] = QObject::tr("Channel %1").arg(i).toStdString();
            
            if (!channel["stream"].is_int64())
                channel["stream"] = i;
            
            if (channel["substreams"].is_string()) {
                auto origSubs = QString::fromStdString(channel["substreams"].as_string());

                std::vector<int> subs;
                for (const QString& s : origSubs.split(","))
                    subs.push_back(s.trimmed().toInt());
                
                channel["substreams"] = subs;
            }
            else if (channel["substreams"].is_array()) {
                auto subs = channel["substreams"];
                for (auto it = subs.array_range().begin(); it != subs.array_range().end(); ++it)
                    if (!it->is_int64()) subs.erase(it);
                
                if (subs.size() == 0)
                    subs.push_back(1);
                
                channel["substreams"] = subs;
            }
            else {
                channel["substreams"] = std::vector<int>{1};
            }

            ++i;
        }
        callback(reply);
    });
}

void Driver::getStatuses(std::function<void(jsoncons::json)> callback)
{
    auto result = std::make_shared<jsoncons::json>();
    auto nvr = dynamic_cast<NVR*>(device);

    if (!nvr) {
        callback(*result);
        return;
    }
    
    if (file.at_path("channels.status.all").is_table()) {
        request("channels.status.all", [callback, result](jsoncons::json reply) {
            if (!reply.is_array()) {
                QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("channels.status.all must return array"));
                return;
            }
            
            for (auto& channel : reply.array_range()) {
                if (!channel.is_object()) {
                    QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("channels.status.all[n] must be object"));
                    return;
                }

                if (!channel["stream"].is_int64() || !channel["online"].is_bool())
                    continue;

                auto stream = QString::number(channel["stream"].as<int>()).toStdString();
                bool online = channel["online"].as_bool();

                (*result)[stream] = online;
            }

            callback(*result);
        });
    }
    else if (file.at_path("channels.status").is_table()) {
        auto pending = std::make_shared<int>(nvr->channels.size());

        if (*pending == 0) {
            callback(*result);
            return;
        }

        for (const auto& channel : nvr->channels) {
            auto stream = channel.get()->stream;

            getStatus(stream, [callback, stream, result, pending](std::optional<bool> reply) {
                if (reply)
                    (*result)[QString::number(stream).toStdString()] = *reply;
                
                if (--(*pending) == 0)
                    callback(*result);
            });
        }
    }
    else callback(*result);
}

void Driver::getStatus(int stream, std::function<void(std::optional<bool>)> callback)
{
    if (stream == -1) {
        if (!file.at_path("device.status").is_table()) {
            callback(std::nullopt);
            return;
        }

        request("device.status", [callback](jsoncons::json reply) {
            if (!reply.is_bool()) {
                QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("device.status must return bool reply"));
                return;
            }

            callback(reply.as_bool());
        });
        return;
    }
    
    if (file.at_path("channels.status").is_table()) {
        request("channels.status", [callback, stream](jsoncons::json reply) {
            if (reply.is_bool())
                callback(reply.as_bool());
            else
                callback(std::nullopt);
        }, stream);
    }
    else if (file.at_path("channels.status.all").is_table()) {
        getStatuses([callback, stream](jsoncons::json reply) {
            auto s = QString::number(stream).toStdString();
            if (reply.contains(s))
                callback(reply[s].as_bool());
            else
                callback(std::nullopt);
        });
    }
    else callback(std::nullopt);
}

QString Driver::getLiveUrl(int stream, int substream)
{
    auto rt = file.at_path("view.live");

    if (!rt.is_table()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("Incomplete implementation: no support for streaming"));
        return "";
    }
    
    if (!rt["url"].is_string()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`url` is required for %1").arg("view.live"));
        return "";
    }

    auto path = QString::fromStdString(rt["url"].as_string()->get())
        .replace("{stream}", QString::number(stream))
        .replace("{substream}", QString::number(substream));
    
    QUrl url("rtsp://" + device->ip);
    url.setPath(path);
    if (!device->username.isEmpty())
        url.setUserName(device->username);
    if (!device->password.isEmpty())
        url.setPassword(device->password);
    return url.toString();
}

QString Driver::getPlaybackUrl(int stream, int substream)
{
    auto rt = file.at_path("view.playback");

    if (!rt.is_table()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("Incomplete implementation: no support for playback"));
        return "";
    }

    if (!rt["url"].is_string()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`url` is required for %1").arg("view.playback"));
        return "";
    }

    auto path = QString::fromStdString(rt["url"].as_string()->get())
        .replace("{stream}", QString::number(stream))
        .replace("{substream}", QString::number(substream));
    
    QUrl url("rtsp://" + device->ip);
    url.setPath(path);
    if (!device->username.isEmpty())
        url.setUserName(device->username);
    if (!device->password.isEmpty())
        url.setPassword(device->password);
    return url.toString();
}

QString Driver::getTimestampFormat()
{
    auto rt = file.at_path("view.playback");

    if (!rt.is_table()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("Incomplete implementation: no support for playback"));
        return "";
    }

    return QString::fromStdString(rt.at_path("timestamp.format").value_or("yyyyMMdd'T'HHmmss'Z'"));
}

void Driver::request(
    const std::string &section,
    std::function<void(jsoncons::json)> callback,
    int stream)
{
    auto rt = file.at_path(section);

    if (!rt.is_table()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("Unsupported functionality: %1").arg(section));
        return;
    }

    if (!rt["path"].is_string()) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`path` is required for %1").arg(section));
        return;
    }

    if (rt.at_path("on.status") && rt.at_path("on.response")) {
        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("Can't resolve %1 reply with both on.status and on.response specified").arg(section));
        return;
    }

    QByteArray method = rt["method"].value_or("GET");
    QString path = QString::fromStdString(rt["path"].value_or(""));
    QUrlQuery params;
    QString bodyType = rt.at_path("body.type").value_or("");
    QByteArray bodyContent = rt.at_path("body.content").value_or("");

    path = resolve(path, stream);
    if (rt["params"].is_table()) {
        rt["params"].as_table()->for_each([&](const toml::key& key, toml::value<std::string> val) mutable {
            QString k = key.data();
            QString v = resolve(val.value_or(""), stream);
            params.addQueryItem(k, v);
        });
    }

    QUrl url("http://" + device->ip);
    url.setPath(path);
    url.setQuery(params);
    if (!device->username.isEmpty())
        url.setUserName(device->username);
    if (!device->password.isEmpty())
        url.setPassword(device->password);
    
    QNetworkRequest request(url);
    if (!bodyType.isEmpty())
        request.setHeader(QNetworkRequest::ContentTypeHeader, bodyType);
    
    qDebug() << "= Send request =";
    qDebug() << method.toStdString() << url;
    qDebug() << "BODY:" << bodyContent.toStdString();

    nm.sendCustomRequest(request, method, bodyContent, nullptr, [=](QRestReply& reply){
        QString rawBody = reply.readText();
        jsoncons::json body = rawBody.startsWith("<")
            ? xmlToJson(rawBody)
            : jsoncons::json::parse(rawBody.toStdString());

        qDebug() << "STATUS:" << reply.httpStatus() << (reply.isSuccess()? "success" : "fail");
        qDebug() << "REPLY:" << rawBody;
        
        jsoncons::json result = false;

        if (auto onStatus = rt.at_path("on.status")) {
            qDebug() << "on.status" << (onStatus.is_array()? "array" : onStatus.is_table()? "table" : "error");

            if (onStatus.is_array()) {
                onStatus.as_array()->for_each([&](toml::value<int64_t>& expected) {
                    if (reply.httpStatus() == expected.get()) {
                        result = true;
                        return false;
                    }
                    return true;
                });
            } else if (onStatus.is_table()) {
                auto actual = std::to_string(reply.httpStatus());
                onStatus.as_table()->for_each([&](const toml::key& expected, toml::value<std::string>& path) {
                    if (actual == expected.str()) {
                        result = jsoncons::jmespath::search(body, path.get());
                        return false;
                    }
                    return true;
                });
            } else {
                QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`on.status` must be table or array (in %1)").arg(section));
            }
        } else if (auto onResponse = rt.at_path("on.response")) {
            qDebug() << "on.response" << (onResponse.is_array_of_tables()? "array" : onResponse.is_string()? "string" : "error");
            
            if (onResponse.is_array_of_tables()) {
                onResponse.as_array()->for_each([&](toml::table& branch) {
                    auto cond = branch["if"];
                    auto then = branch["then"];

                    if (!cond.is_string() || !then.is_string()) {
                        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`on.response` must contain `if` and `then` (in %1)").arg(section));
                        return false;
                    }

                    auto condResult = jsoncons::jmespath::search(body, cond.value_or("`false`"));

                    if (!condResult.is_bool()) {
                        QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`if` must evaluate to bool (in %1)").arg(section));
                        return false;
                    }

                    if (condResult.as_bool()) {
                        result = jsoncons::jmespath::search(body, then.value_or(""));
                        return false;
                    }
                    return true;
                });
            } else if (onResponse.is_string()) {
                result = jsoncons::jmespath::search(body, onResponse.value_or(""));
            } else {
                QMessageBox::warning(nullptr, QObject::tr("Broken driver"), QObject::tr("`on.response` must be array or string (in %1)").arg(section));
            }
        } else {
            qDebug() << "no on.*";
            result = reply.isSuccess();
        }

        callback(result);
    });
}

jsoncons::json Driver::xmlToJson(const QString& data)
{
    QStack<jsoncons::json> stack;
    QXmlStreamReader xml(data);

    while (!xml.atEnd() && !xml.hasError()) {
        auto token = xml.readNext();
        switch (token) {

            case QXmlStreamReader::StartElement: {
                jsoncons::json obj;
                for (const auto& attr : xml.attributes())
                    obj["@" + str(attr.name())] = infer(attr.value());
                stack.push(obj);
                break;
            }

            case QXmlStreamReader::EntityReference:
            case QXmlStreamReader::Characters: {
                if (stack.isEmpty() || xml.isWhitespace())
                    break;

                const jsoncons::json text = infer(xml.text());
                auto& curr = stack.top();

                if (curr.contains("$")) {
                    auto& prev = curr["$"];
                    if (prev.is_array())
                        prev.push_back(text);
                    else {
                        jsoncons::json arr(jsoncons::json_array_arg, {prev, text});
                        curr["$"] = arr;
                    }
                } else
                    curr["$"] = text;
                
                break;
            }

            case QXmlStreamReader::EndElement: {
                if (stack.size() <= 1)
                    break;
                
                const auto name = str(xml.name());
                auto curr = stack.pop();
                auto& parent = stack.top();

                if (curr.empty())
                    break;
                if (curr.size() == 1 && curr.contains("$"))
                    curr = std::move(curr["$"]);
                
                if (parent.contains(name)) {
                    auto& prev = parent[name];
                    if (prev.is_array())
                        prev.push_back(curr);
                    else {
                        jsoncons::json arr(jsoncons::json_array_arg, {prev, curr});
                        parent[name] = arr;
                    }
                } else
                    parent[name] = curr;

                break;
            }

            default: break;
        }
    }

    if (xml.hasError())
        QMessageBox::critical(nullptr, QObject::QObject::tr("Driver error"), xml.errorString());

    return stack.top();
}

QString Driver::resolve(const QString& string, int stream) const
{
    QString s(string);
    s.replace("{name}", device->name);
    s.replace("{ip}", device->ip);
    s.replace("{port}", QString::number(device->port));
    s.replace("{username}", device->username);
    s.replace("{password}", device->password);
    s.replace("{creds}", getCreds());
    s.replace("{stream}", QString::number(stream));
    return s;
}

QString Driver::getCreds() const
{
    QString s = device->ip;
    if (!device->username.isEmpty())
        s.prepend(device->username + "@");
    if (!device->password.isEmpty())
        s.insert(s.indexOf("@"), ":" + device->password);
    return s;
}

jsoncons::json Driver::infer(const QStringView &value)
{
    if (value == "true")
        return true;
    
    if (value == "false")
        return false;

    bool ok;
    
    int i = value.toInt(&ok);
    if (ok)
        return i;

    double d = value.toDouble(&ok);
    if (ok)
        return d;
    
    return value.toString().toStdString();
}

std::string Driver::str(const QStringView& value)
{
    return value.toString().toStdString();
}
