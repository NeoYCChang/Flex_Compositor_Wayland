#include "gstencoderthread.h"
#include "gstencoder.h"

GstEncoderThread::GstEncoderThread(GstEncoder* mainEncoder, int w, int h, quint16 port, QObject *parent)
    : QObject{parent}, m_mainEncoder(mainEncoder), m_width(w), m_height(h), m_port(port)
{
    m_thread = new QThread();
    this->moveToThread(m_thread);
    connect(m_thread, &QThread::started, this, &GstEncoderThread::initialize, Qt::DirectConnection);
    m_thread->start();
}

GstEncoderThread::~GstEncoderThread()
{
    gst_element_send_event(m_pipeline, gst_event_new_eos());
    gst_element_set_state(m_pipeline, GST_STATE_NULL);
    gst_object_unref(m_appsrc);
    gst_object_unref(m_appsink);
    gst_object_unref(m_pipeline);
    if(m_thread){
        m_thread->requestInterruption();
        m_thread->quit();         // Asks event loop to exit (if you use one)
        m_thread->wait();         // Blocks until thread exits
    }
    delete m_thread;
    if (m_frameData) {
        g_free(m_frameData);
        m_frameData = nullptr;
    }
    delete m_webSocketServer;
}

void GstEncoderThread::enqueueImage(const QImage &image) {
    //qDebug() << "enqueueImage";
    if (image.size() != QSize(m_width, m_height)) {
        qWarning() << "Image size mismatch";
        return;
    }
    memcpy(m_frameData, image.bits(), m_frameSize);
    GstBuffer *buffer = gst_buffer_new_wrapped_full(
        GST_MEMORY_FLAG_READONLY,
        m_frameData,
        m_frameSize,
        0,
        m_frameSize,
        nullptr, // no custom free function
        nullptr
        );
    // GstBuffer* buffer = gst_buffer_new_wrapped((gpointer)copiedImage.bits(),copiedImage.sizeInBytes());


    GstFlowReturn ret;
    g_signal_emit_by_name(m_appsrc, "push-buffer", buffer, &ret);
    gst_buffer_unref(buffer);
    if (ret != GST_FLOW_OK) {
        qWarning() << "Failed to push buffer";
    }
}

void GstEncoderThread::onSendTouchEvent(const QByteArray &json)
{
    std::unique_ptr<QJsonDocument> doc = TouchMapper::decodeToJson(json);
    QList<TouchMapper::MotionEvent> events = TouchMapper::obtainFromQJsonDocument(doc.get(), m_mainEncoder->getTextureCropSize()->crop);
    emit sendTouchEvent(events);
}

GstFlowReturn GstEncoderThread::onNewSample(GstAppSink *sink, gpointer user_data)
{
    GstEncoderThread *self = static_cast<GstEncoderThread *>(user_data);
    GstSample *sample = gst_app_sink_pull_sample(sink);

    if (!sample)
        return GST_FLOW_OK;

    GstBuffer *buffer = gst_sample_get_buffer(sample);
    GstMapInfo map;
    if (gst_buffer_map(buffer, &map, GST_MAP_READ)) {
        QByteArray encodedData = QByteArray::fromRawData((const char *)map.data, map.size);
        // int offSet = 4;

        // int type = (static_cast<unsigned char>(encodedData[offSet]) & 0x7E) >> 1;
        // qDebug()<<type;
        // // // qDebug()<<encodedData.size();


        emit self->encodedFrame(encodedData);
        gst_buffer_unmap(buffer, &map);
    }

    gst_sample_unref(sample);
    return GST_FLOW_OK;
}

void GstEncoderThread::createPipeLine()
{
    gst_init(nullptr, nullptr);

<<<<<<< HEAD
    //    m_pipeline = gst_parse_launch(
    //        "appsrc name=src is-live=true ! videoconvert ! video/x-raw,format=I420 ! x265enc tune=zerolatency key-int-max=60 speed-preset=ultrafast bitrate=4150 ! "
    //        "h265parse config-interval=-1 ! "
    //        "video/x-h265, stream-format=byte-stream ! appsink name=sink emit-signals=true", nullptr);

    m_pipeline = gst_parse_launch(
        "appsrc name=src is-live=true ! nvvidconv ! video/x-raw(memory:NVMM),format=(string)NV12 ! nvv4l2h265enc preset-level=1 control-rate=1 bitrate=4150000 ! "
        "h265parse config-interval=-1 ! "
        "video/x-h265, stream-format=byte-stream ! appsink name=sink emit-signals=true", nullptr);
=======
//    m_pipeline = gst_parse_launch(
//        "appsrc name=src is-live=true ! videoconvert ! video/x-raw,format=I420 ! x265enc tune=zerolatency key-int-max=60 speed-preset=ultrafast bitrate=4150 ! "
//        "h265parse config-interval=-1 ! "
//        "video/x-h265, stream-format=byte-stream ! appsink name=sink emit-signals=true", nullptr);

//    m_pipeline = gst_parse_launch(
//        "appsrc name=src is-live=true ! nvvidconv ! video/x-raw(memory:NVMM),format=(string)NV12 ! nvv4l2h265enc preset-level=1 control-rate=1 bitrate=4150000 ! "
//          "h265parse config-interval=-1 ! "
//        "video/x-h265, stream-format=byte-stream ! appsink name=sink emit-signals=true", nullptr);

    // h264parse can add AUD (Access Unit Delimiter)
//    m_pipeline = gst_parse_launch(
//        "appsrc name=src is-live=true ! nvvidconv ! video/x-raw(memory:NVMM),format=(string)NV12 ! nvv4l2h264enc preset-level=1 control-rate=1 bitrate=4150000 ! "
//        "h264parse config-interval=-1 ! "
//        "video/x-h264, stream-format=byte-stream ! appsink name=sink emit-signals=true", nullptr);
    m_pipeline = gst_parse_launch(
        "appsrc name=src is-live=true ! nvvidconv ! video/x-raw(memory:NVMM),format=(string)NV12 ! nvv4l2h264enc insert-sps-pps=true iframeinterval=30 preset-level=1 control-rate=1 bitrate=4150000 ! "
        "video/x-h264, stream-format=byte-stream ! appsink name=sink emit-signals=true", nullptr);
>>>>>>> [1.5.2.0] 2025_07_17

    m_appsrc = gst_bin_get_by_name(GST_BIN(m_pipeline), "src");
    m_appsink = gst_bin_get_by_name(GST_BIN(m_pipeline), "sink");

    // set appsrc caps
    GstCaps *caps = gst_caps_new_simple("video/x-raw",
                                        "format", G_TYPE_STRING, "BGRx",
                                        "width", G_TYPE_INT, m_width,
                                        "height", G_TYPE_INT, m_height,
                                        "framerate", GST_TYPE_FRACTION, 60, 1,
                                        nullptr);
    gst_app_src_set_caps(GST_APP_SRC(m_appsrc), caps);
    gst_caps_unref(caps);
    g_object_set(m_appsrc,
                 "block", FALSE,
<<<<<<< HEAD
=======
                 "leaky-type", 2,
>>>>>>> [1.5.2.0] 2025_07_17
                 nullptr);

    // set appsink to use signal mode
    g_object_set(m_appsink, "emit-signals", TRUE, nullptr);
    g_signal_connect(m_appsink, "new-sample", G_CALLBACK(GstEncoderThread::onNewSample), this);

    GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        qWarning() << "Pipeline failed to start";
    }
    m_frameSize = m_width * m_height * 4; // BGRA = 4 bytes per pixel
    m_frameData = static_cast<quint8 *>(g_malloc(m_frameSize)); // GStreamer uses g_malloc-compatible memory
}

void GstEncoderThread::createWebSocketServer()
{
    m_webSocketServer = new WebSocketServer(m_port, this);
    connect(this, &GstEncoderThread::encodedFrame, m_webSocketServer, &WebSocketServer::sendMessageToAll,  Qt::QueuedConnection);
    connect(m_webSocketServer, &WebSocketServer::sendTouchEvent, this, &GstEncoderThread::onSendTouchEvent,  Qt::QueuedConnection);
}

void GstEncoderThread::initialize()
{
    createWebSocketServer();
    createPipeLine();
}
