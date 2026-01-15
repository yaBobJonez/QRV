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
    setText(tr("Drop a device here"));

    properties["latency"] = "200";
    properties["protocols"] = "udp+tcp";

    connect(thread, &RenderThread::newFrame, this, &VideoWidget::onNewFrame);
    connect(thread, &RenderThread::openError, this, &VideoWidget::onOpenError);
    connect(thread, &RenderThread::frameReadError, this, &VideoWidget::onFrameReadError);
}

void VideoWidget::setStreamable(const QString &url)
{
    this->url = url;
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

void VideoWidget::togglePause() const
{
    thread->pause(!thread->isPaused());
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
