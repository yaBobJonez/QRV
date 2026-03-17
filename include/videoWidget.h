#pragma once

#include <QLabel>
#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include "renderThread.h"
#include "model.h"

class VideoWidget : public QLabel
{
    Q_OBJECT
    Q_PROPERTY(bool live MEMBER isLive)
    Q_PROPERTY(QString substreams MEMBER substreams)
    Q_PROPERTY(QString protocols READ protocols WRITE setProtocols)
    Q_PROPERTY(int latency READ latency WRITE setLatency)

public:
    explicit VideoWidget(DeviceModel *model, QWidget *parent = nullptr);

    void load(const QJsonObject& json);
    QJsonObject save() const;

    DeviceModel *model;
    QStringList rtspUrls(QUuid id);
    QString timeFormat(QUuid id);

    QString substreams = tr("Auto");
    inline QString protocols() const { return properties["protocols"]; }
    inline void setProtocols(const QString& value) { properties["protocols"] = value; }
    inline int latency() const { return properties["latency"].toInt(); }
    inline void setLatency(int value) { properties["latency"] = QString::number(value); }

    void setStreamable(QUuid id);
    void play(const QDateTime& dt = QDateTime::currentDateTime());
    void seek(int relPos);
    void restart();
    inline void setPaused(bool paused) { thread->pause(paused); }
    inline bool paused() const { return thread->isPaused(); }

protected:
    RenderThread *thread;
    QPixmap lastFrame;
    QDateTime currTime;

    QUuid streamable;
    QDateTime startTime;
    QStringList urls;
    QMap<QString, QString> properties;
    QString timestampFormat;

    bool isLive = true;

    void onNewFrame(qint64 pts, QImage frame);
    void onOpenError(QString message);
    void onFrameReadError();

    void resizeEvent(QResizeEvent *event) override;
};
