#include "../include/videoWidget.h"
#include <QTimeZone>

VideoWidget::VideoWidget(QWidget *parent)
: QLabel(parent)
, thread(new RenderThread(this))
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

VideoWidget* VideoWidget::load(const QJsonObject &json, QWidget *parent)
{
    auto videoWidget = new VideoWidget(parent);
    videoWidget->setStreamable(json["streamable"].toString());
    videoWidget->setLatency(json["latency"].toInt());
    videoWidget->setProtocols(json["protocols"].toString());
    videoWidget->play(QDateTime::fromString(json["time"].toString(), Qt::ISODate));
    if (json["paused"].toBool())
        videoWidget->setPaused(true);
    return videoWidget;
}

QJsonObject VideoWidget::save() const
{
    QJsonObject json;
    json["streamable"] = url;
    json["time"] = currTime.toString(Qt::ISODate);
    json["paused"] = paused();
    json["latency"] = latency();
    json["protocols"] = protocols();
    return json;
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
