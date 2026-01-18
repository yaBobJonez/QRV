#pragma once

#include <QLabel>
#include <QDateTime>
#include <QJsonObject>
#include "renderThread.h"

class VideoWidget : public QLabel
{
    Q_OBJECT
    Q_PROPERTY(bool live MEMBER isLive)
    Q_PROPERTY(QString protocols READ protocols WRITE setProtocols)

public:
    explicit VideoWidget(QWidget *parent = nullptr);

    static VideoWidget* load(const QJsonObject& json, QWidget *parent = nullptr);
    QJsonObject save() const;

    inline QString protocols() const { return properties["protocols"]; }
    inline void setProtocols(const QString& value) { properties["protocols"] = value; }
    inline int latency() const { return properties["latency"].toInt(); }
    inline void setLatency(int value) { properties["latency"] = QString::number(value); }

    void setStreamable(const QString& url) { this->url = url; };
    void play(const QDateTime& dt = QDateTime::currentDateTime());
    void seek(int relPos);
    inline void setPaused(bool paused) { thread->pause(paused); }
    inline bool paused() const { return thread->isPaused(); }

protected:
    RenderThread *thread;
    QPixmap lastFrame;
    QDateTime currTime;

    QString url;
    QDateTime startTime;
    QMap<QString, QString> properties;

    bool isLive = true;

    void onNewFrame(qint64 pts, QImage frame);
    void onOpenError(QString message);
    void onFrameReadError();

    void resizeEvent(QResizeEvent *event) override;
};
