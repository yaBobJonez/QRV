#include "../include/renderThread.h"
#include <QImage>
#include <gst/gst.h>
#include <gst/app/gstappsink.h>
#include <gst/pbutils/pbutils.h>

RenderThread::RenderThread(QObject *parent)
: QThread(parent)
{
    gst_init(nullptr, nullptr);
}

RenderThread::~RenderThread()
{
    requestInterruption();
    pause(false);
    wait();
}

void RenderThread::open(const QStringList& urls, const QMap<QString, QString>& properties)
{
    QStringList pairs;
    for (auto [k, v] : properties.asKeyValueRange())
        pairs << QString("%1=%2").arg(k, v);
    
    QMutexLocker locker(&mutex);
    this->urls = urls;
    this->properties = pairs.join(' ');
    switchStreamRequested = true;
}

void RenderThread::pause(bool paused)
{
    QMutexLocker locker(&mutex);
    this->paused = paused;
    if (!paused)
        pauseCondition.wakeAll();
}

bool RenderThread::isPaused()
{
    QMutexLocker locker(&mutex);
    return paused;
}

void RenderThread::nextFrame()
{
    QMutexLocker locker(&mutex);
    pauseCondition.wakeAll();
}

void RenderThread::run()
{
    while (!isInterruptionRequested()) {
        QString pipelineStr = QString(
            "fallbackswitch name=fs "
            "! decodebin ! videoconvert "
            "! appsink name=output caps=video/x-raw,format=BGRx drop=true "
        );
        {
            QMutexLocker locker(&mutex);
            for (auto& url : this->urls) {
                pipelineStr += QString(
                    "rtspsrc location=\"%1\" onvif-mode=true %2 "
                    "! parsebin "
                    "! fs. "
                ).arg(url)
                 .arg(properties);
            }
            switchStreamRequested = false;
        }

        GError *error = nullptr;
        GstElement *pipeline = gst_parse_launch(pipelineStr.toUtf8().constData(), &error);
        if (error) {
            emit openError(error->message);
            g_error_free(error);
            if (pipeline)
                gst_object_unref(pipeline);
            msleep(1000);
            continue;
        }
        GstBus *bus = gst_element_get_bus(pipeline);
        GstElement *appsink = gst_bin_get_by_name(GST_BIN(pipeline), "output");

        gst_element_set_state(pipeline, GST_STATE_PLAYING);

        GstMessage *msg = gst_bus_timed_pop_filtered(
            bus, 500 * GST_MSECOND,
            (GstMessageType)(GST_MESSAGE_ERROR | GST_MESSAGE_ELEMENT)
        );
        if (msg) {
            if (gst_is_missing_plugin_message(msg)) {
                gchar *desc = gst_missing_plugin_message_get_description(msg);
                gchar *detail = gst_missing_plugin_message_get_installer_detail(msg);
                emit openError(tr("missing plugin %1: %2").arg(detail).arg(desc));
                g_free(desc);
                g_free(detail);
            } else if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
                GError *err = nullptr;
                gchar *debug = nullptr;
                gst_message_parse_error(msg, &err, &debug);
                emit openError(err ? err->message : tr("unknown GStreamer error"));
                g_error_free(err);
                g_free(debug);
            }
            gst_message_unref(msg);
            if (bus)
                gst_object_unref(bus);
            if (appsink)
                gst_object_unref(appsink);
            if (pipeline) {
                gst_element_set_state(pipeline, GST_STATE_NULL);
                gst_object_unref(pipeline);
            }
            msleep(1000);
            continue;
        }
        
        while (!isInterruptionRequested() && !switchStreamRequested) {
            GstSample *sample = gst_app_sink_try_pull_sample(GST_APP_SINK(appsink), GST_SECOND);
            if (!sample) {
                emit frameReadError();
                msleep(10);
                continue;
            }

            GstBuffer *buffer = gst_sample_get_buffer(sample);
            GstCaps *caps = gst_sample_get_caps(sample);
            GstStructure *structure = gst_caps_get_structure(caps, 0);

            GstSegment *segment = gst_sample_get_segment(sample);
            GstClockTime pts = GST_BUFFER_PTS(buffer);
            GstClockTime streamTime = gst_segment_to_stream_time(segment, GST_FORMAT_TIME, pts);
            auto timestamp = GST_TIME_AS_MSECONDS(streamTime);

            int width, height;
            GstMapInfo map;
            gst_structure_get_int(structure, "width", &width);
            gst_structure_get_int(structure, "height", &height);
            if (gst_buffer_map(buffer, &map, GST_MAP_READ)) {
                QImage frame(map.data, width, height, QImage::Format_RGB32);
#ifdef PRIVACY_MASKS
                frame = frame.scaled(width / 50, height / 50).scaled(width, height);
#endif
                emit newFrame(timestamp, frame);
                gst_buffer_unmap(buffer, &map);
            }

            mutex.lock();
            if (paused) {
                gst_element_set_state(pipeline, GST_STATE_PAUSED);
                pauseCondition.wait(&mutex);
                gst_element_set_state(pipeline, GST_STATE_PLAYING);
            }
            mutex.unlock();

            gst_sample_unref(sample);
        }

        if (bus)
            gst_object_unref(bus);
        if (appsink)
            gst_object_unref(appsink);
        if (pipeline) {
            gst_element_set_state(pipeline, GST_STATE_NULL);
            gst_object_unref(pipeline);
        }
    }
}
