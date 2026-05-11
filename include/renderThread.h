#pragma once

#include <gst/gst.h>
#include <gst/app/gstappsink.h>
#include <QThread>
#include <QMutexLocker>
#include <QWaitCondition>
#include <QMap>
#include <QList>

class RenderThread : public QThread
{
    Q_OBJECT

public:
    explicit RenderThread(QObject *parent = nullptr);
    ~RenderThread() override;

    void open(const QStringList& urls, const QMap<QString, QString>& properties);
    void pause(bool pause = true);
    bool isPaused();
    void nextFrame();

signals:
    void newFrame(qint64 pts, QImage frame);
    void openError(QString message);
    void frameReadError();

protected:
    void run() override;

    QStringList urls;
    QString properties;

private:
    QMutex mutex;
    QWaitCondition pauseCondition;
    bool paused = false;
    bool switchStreamRequested = false;

    QString composePipelineString();
    std::tuple<GstElement*, GstBus*, GstAppSink*> setupPipeline(QString pipelineStr);
    bool pollForErrors(GstBus *bus);
    void processFrame(GstSample *sample);
    void cleanup(GstElement *pipeline, GstBus *bus, GstAppSink *appsink);
};
