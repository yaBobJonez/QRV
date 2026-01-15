#pragma once

#include <QLabel>
#include <QDateTime>
#include "renderThread.h"

class VideoWidget : public QLabel
{
    Q_OBJECT
    Q_PROPERTY(bool live MEMBER isLive)
    Q_PROPERTY(QString protocols READ getProtocols WRITE setProtocols)

public:
    explicit VideoWidget(QWidget *parent = nullptr);

    QString getProtocols() const { return properties["protocols"]; }
    void setProtocols(const QString& protocols) { properties["protocols"] = protocols; }

    void setStreamable(const QString& url);
    void play(const QDateTime& dt = QDateTime::currentDateTime());
    void seek(int relPos);
    void togglePause() const;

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
