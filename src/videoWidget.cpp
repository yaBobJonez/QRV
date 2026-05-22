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
    isLive = json.value("live").toBool(true);
    setStreamable(QUuid(json["streamable"].toString()));
    substreams = json.value("substreams").toString(tr("Auto"));
    setLatency(json["latency"].toInt());
    setProtocols(json["protocols"].toString());

    play(QDateTime::fromString(json["time"].toString(), Qt::ISODate));
    if (json["paused"].toBool())
        setPaused(true);
}

QJsonObject VideoWidget::save() const
{
    QJsonObject json;
    json["live"] = isLive;
    json["streamable"] = streamable.toString();
    json["time"] = currTime.toString(Qt::ISODate);
    json["paused"] = paused();
    json["substreams"] = substreams;
    json["latency"] = latency();
    json["protocols"] = protocols();
    return json;
}

QStringList VideoWidget::rtspUrls(QUuid id)
{
    if (!model->byId.contains(id))
        return {};
    
    Streamable *streamable = model->byId[id];

    QStringList urls;
    if (auto channel = dynamic_cast<Channel*>(streamable)) {
        for (int sub : channel->substreams)
            urls << (
                isLive
                ? channel->parent->driver->getLiveUrl(channel->stream, sub)
                : channel->parent->driver->getPlaybackUrl(channel->stream, sub)
            );
    } else if (auto camera = dynamic_cast<Camera*>(streamable)) {
        urls << (
            isLive
            ? camera->driver->getLiveUrl(1, 1)
            : camera->driver->getPlaybackUrl(1, 1)
        );
    }
    return urls;
}

QString VideoWidget::timeFormat(QUuid id)
{
    if (!model->byId.contains(id))
        return "";
    
    Streamable *streamable = model->byId[id];
    if (auto channel = dynamic_cast<Channel*>(streamable))
        return channel->parent->driver->getTimestampFormat();
    if (auto camera = dynamic_cast<Camera*>(streamable))
        return camera->driver->getTimestampFormat();
    return "";
}

void VideoWidget::setStreamable(QUuid id)
{
    this->streamable = id;
    this->urls = rtspUrls(id);
    this->timestampFormat = timeFormat(id);

    if (this->urls.size() > 1) {
        if (this->substreams == tr("Primary"))
            this->urls = { this->urls[0] };
        else if (this->substreams == tr("Secondary"))
            this->urls = { this->urls[1] };
        else if (this->substreams == tr("Last"))
            this->urls = { this->urls.last() };
    }
}

void VideoWidget::play(const QDateTime &dt)
{
    startTime = dt;

    QStringList urls;
    if (isLive)
        urls = this->urls;
    else for (const auto& url : this->urls)
        urls << url.arg(startTime.toString(this->timestampFormat));
    
    thread->open(urls, properties);
    thread->start();
}

void VideoWidget::seek(int relPos)
{
    startTime = currTime.addSecs(relPos);

    QStringList urls;
    if (isLive)
        urls = this->urls;
    else for (const auto& url : this->urls)
        urls << url.arg(startTime.toString(this->timestampFormat));
    
    thread->open(urls, properties);
    thread->nextFrame();
}

void VideoWidget::restart()
{
    this->setStreamable(this->streamable);
    this->seek(0);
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
