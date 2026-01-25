#include "../include/videoWidget.h"
#include <QTimeZone>
#include "videoWidget.h"

VideoWidget::VideoWidget(DeviceModel *model, QWidget *parent)
: QLabel(parent)
, thread(new RenderThread(this)), model(model)
{
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    setStyleSheet("background-color: #333; color: snow;");
    setFrameShape(QFrame::Box);
    setAlignment(Qt::AlignCenter);
    setText(tr("Loading…"));

    properties["protocols"] = "udp+tcp";
    properties["latency"] = "200";

    connect(thread, &RenderThread::newFrame, this, &VideoWidget::onNewFrame);
    connect(thread, &RenderThread::openError, this, &VideoWidget::onOpenError);
    connect(thread, &RenderThread::frameReadError, this, &VideoWidget::onFrameReadError);
}

void VideoWidget::load(const QJsonObject &json)
{
    setStreamable(QUuid(json["streamable"].toString()));
    setLatency(json["latency"].toInt());
    setProtocols(json["protocols"].toString());
    play(QDateTime::fromString(json["time"].toString(), Qt::ISODate));
    if (json["paused"].toBool())
        setPaused(true);
}

QJsonObject VideoWidget::save() const
{
    QJsonObject json;
    json["streamable"] = streamable.toString();
    json["time"] = currTime.toString(Qt::ISODate);
    json["paused"] = paused();
    json["latency"] = latency();
    json["protocols"] = protocols();
    return json;
}

// TODO other streams, playback
QString VideoWidget::rtspUrl(QUuid id)
{
    if (!model->byId.contains(id))
        return "";
    Streamable *streamable = model->byId[id];
    if (auto channel = dynamic_cast<Channel*>(streamable))
        return channel->parent->driver->getLiveUrl(channel->stream, channel->substreams[0]);
    else if (auto camera = dynamic_cast<Camera*>(streamable))
        return camera->driver->getLiveUrl(1, 1);
    else
        return "";
}

void VideoWidget::setStreamable(QUuid id)
{
    this->streamable = id;
    this->url = rtspUrl(id);
}

void VideoWidget::play(const QDateTime &dt)
{
    startTime = dt;
    QString url = this->url.arg(startTime.toString("yyyyMMdd't'HHmmss'z'"));
    thread->open(url, properties);
    thread->start();
}

void VideoWidget::seek(int relPos)
{
    startTime = currTime.addSecs(relPos);
    QString url = this->url.arg(startTime.toString("yyyyMMdd't'HHmmss'z'"));
    thread->open(url, properties);
    thread->nextFrame();
}

void VideoWidget::onNewFrame(qint64 pts, QImage frame)
{
    currTime = startTime.addMSecs(pts);
    lastFrame = QPixmap::fromImage(frame);
    setPixmap(lastFrame.scaled(width(), height(), Qt::KeepAspectRatio));
}

void VideoWidget::onOpenError(QString message)
{
    clear();
    setText(tr("Failed to load:\n%1").arg(message));
}

void VideoWidget::onFrameReadError()
{
    clear();
    setText(tr("Connection lost"));
}

void VideoWidget::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    if (!pixmap().isNull())
        setPixmap(lastFrame.scaled(width(), height(), Qt::KeepAspectRatio));
}
