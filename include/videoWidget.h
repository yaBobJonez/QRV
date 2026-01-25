#pragma once

#include <QLabel>
#include <QDateTime>
#include <QJsonObject>
#include "renderThread.h"
#include "model.h"

class VideoWidget : public QLabel
{
    Q_OBJECT
    Q_PROPERTY(bool live MEMBER isLive)
    Q_PROPERTY(QString protocols READ protocols WRITE setProtocols)

public:
    explicit VideoWidget(DeviceModel *model, QWidget *parent = nullptr);

    void load(const QJsonObject& json);
    QJsonObject save() const;

    DeviceModel *model;
    QString rtspUrl(QUuid id);

    inline QString protocols() const { return properties["protocols"]; }
    inline void setProtocols(const QString& value) { properties["protocols"] = value; }
    inline int latency() const { return properties["latency"].toInt(); }
    inline void setLatency(int value) { properties["latency"] = QString::number(value); }

    void setStreamable(QUuid id);
    void play(const QDateTime& dt = QDateTime::currentDateTime());
    void seek(int relPos);
    inline void setPaused(bool paused) { thread->pause(paused); }
    inline bool paused() const { return thread->isPaused(); }

protected:
    RenderThread *thread;
    QPixmap lastFrame;
    QDateTime currTime;
    QString url;

    QUuid streamable;
    QDateTime startTime;
    QMap<QString, QString> properties;

    bool isLive = true;

    void onNewFrame(qint64 pts, QImage frame);
    void onOpenError(QString message);
    void onFrameReadError();

    void resizeEvent(QResizeEvent *event) override;
};
