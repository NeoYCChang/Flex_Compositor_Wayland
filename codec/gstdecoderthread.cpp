#include "gstdecoderthread.h"

GstDecoderThread::GstDecoderThread(int w, int h, QString ip, quint16 port, QObject *parent)
    : QObject{parent}, m_width(w), m_height(h)
{
    m_thread = new QThread();
    this->moveToThread(m_thread);
    connect(m_thread, &QThread::started, this, &GstDecoderThread::initialize, Qt::DirectConnection);
    m_thread->start();
    m_url = QUrl(QString("ws://%1:%2").arg(ip, QString::number(port)));
}

GstDecoderThread::~GstDecoderThread()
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
    delete m_webSocketClient;
    m_decodeDataY->clear();
    delete m_decodeDataY;
    m_decodeDataUV->clear();
    delete m_decodeDataUV;
    m_pipelineActive = false;
    if (m_restartTimer && m_restartTimer->isActive()) {
        m_restartTimer->stop();
    }
}

void GstDecoderThread::fillTexturData(QOpenGLTexture *texture)
{
    // QMutexLocker locker(&m_mutex);
    // if(texture && m_decodeData){
    //     texture->setData(QOpenGLTexture::RGBA, QOpenGLTexture::UInt8, m_decodeData->data());
    // }
}

void GstDecoderThread::fillTexturData(QOpenGLTexture* textureY, QOpenGLTexture* textureUV)
{
    QMutexLocker locker(&m_mutex);
    if(textureY && textureUV && m_decodeDataY && m_decodeDataUV){
        textureY->setData(QOpenGLTexture::Red, QOpenGLTexture::UInt8, m_decodeDataY->data());
        textureUV->setData(QOpenGLTexture::RG, QOpenGLTexture::UInt8, m_decodeDataUV->data());
    }
}

void GstDecoderThread::onSendTouchEvent(QList<TouchMapper::MotionEvent> event)
{
    for (TouchMapper::MotionEvent &ev : event) {
        ev.name = ev.name + m_url.toString();
        ev.decoder_width = m_width;
        ev.decoder_height = m_height;
        std::unique_ptr<QJsonDocument> doc = TouchMapper::encodeToJson(ev);
        emit sendTouchEvent(doc->toJson(QJsonDocument::Indented));
    }

}

void GstDecoderThread::enqueueEncodedData(const QByteArray &data)
{
    if (!m_pipelineActive || !m_appsrc) {
        qWarning() << "enqueueEncodedData: Pipeline inactive or appsrc is null. Dropping packet.";
        return;
    }
//    qDebug()<<"enqueueEncodedData"<<data.size();
   GstBuffer* buffer = gst_buffer_new_allocate(nullptr, data.size(), nullptr);
   GstMapInfo map;
   gst_buffer_map(buffer, &map, GST_MAP_WRITE);
   memcpy(map.data, data.constData(), data.size());
   gst_buffer_unmap(buffer, &map);

    // memcpy(m_frameData, data.constData(), data.size());
    // GstBuffer *buffer = gst_buffer_new_wrapped_full(
    //     GST_MEMORY_FLAG_READONLY,
    //     m_frameData,
    //     data.size(),
    //     0,
    //     data.size(),
    //     nullptr, // no custom free function
    //     nullptr
    //     );

    GstFlowReturn ret;
    g_signal_emit_by_name(m_appsrc, "push-buffer", buffer, &ret);
    gst_buffer_unref(buffer);
    if (ret != GST_FLOW_OK) {
        qWarning() << "Failed to push buffer";
    }
}

void GstDecoderThread::onDecodeFrame(QByteArray data)
{
    // QMutexLocker locker(&m_mutex);
    // qDebug()<< data.size() << m_frameSize;
    // if(data.size() == m_frameSize){
    //     memcpy(m_decodeData->data(), data.data(), data.size());
    //     emit triggerRender();
    // }
}

void GstDecoderThread::onDecodeFrameYUV(QByteArray dataY, QByteArray dataUV)
{
    QMutexLocker locker(&m_mutex);
    uint32_t dataSize = dataY.size() + dataUV.size();
    if(dataSize == m_frameSize){
        memcpy(m_decodeDataY->data(), dataY.data(), dataY.size());
        memcpy(m_decodeDataUV->data(), dataUV.data(), dataUV.size());
        emit triggerRender();
    }
}

GstFlowReturn GstDecoderThread::onNewSample(GstAppSink *sink, gpointer user_data)
{
    GstDecoderThread *self = static_cast<GstDecoderThread *>(user_data);
    GstSample *sample = gst_app_sink_pull_sample(sink);

    if (!sample)
        return GST_FLOW_OK;


    GstBuffer *buffer = gst_sample_get_buffer(sample);
    if (!buffer)
        return GST_FLOW_OK;

    GstVideoInfo info;
    if (gst_video_info_from_caps(&info, gst_sample_get_caps(sample))) {
        GstVideoFrame frame;
        if (gst_video_frame_map(&frame, &info, buffer, GST_MAP_READ)) {
            const guint8* y_data = static_cast<const guint8*>GST_VIDEO_FRAME_PLANE_DATA(&frame, 0); //Get Y frame
            const guint8* uv_data = static_cast<const guint8*>GST_VIDEO_FRAME_PLANE_DATA(&frame, 1); //Get UV frame
            int y_stride = GST_VIDEO_FRAME_PLANE_STRIDE(&frame, 0);
            int uv_stride = GST_VIDEO_FRAME_PLANE_STRIDE(&frame, 1);
            int height = info.height;

            QByteArray decodedDataY = QByteArray::fromRawData((const char *)y_data, y_stride * height);
            QByteArray decodedDataUV = QByteArray::fromRawData((const char *)uv_data, uv_stride * height/2);

            //emit self->decodeFrameYUV(decodedDataY, decodedDataUV);
            self->onDecodeFrameYUV(decodedDataY, decodedDataUV);
            gst_video_frame_unmap(&frame);
        }
    }

//     GstBuffer *buffer = gst_sample_get_buffer(sample);
//     GstMapInfo map;
//     if (gst_buffer_map(buffer, &map, GST_MAP_READ)) {
//         QByteArray decodedData = QByteArray::fromRawData((const char *)map.data, map.size);
//         // int offSet = 4;

//         // int type = (static_cast<unsigned char>(encodedData[offSet]) & 0x7E) >> 1;
// //       qDebug()<<encodedData.size();
// //        QImage image(reinterpret_cast<const uchar *>(map.data), 1920, 1080, QImage::Format_RGBA8888);
// //        image.save("./imag.png");
//         // // // qDebug()<<encodedData.size();


//         emit self->decodeFrame(decodedData);
//         gst_buffer_unmap(buffer, &map);
//     }

    gst_sample_unref(sample);
    return GST_FLOW_OK;
}

bool GstDecoderThread::createPipeLine()
{
    gst_init(nullptr, nullptr);

    m_pipeline = gst_parse_launch(
        "appsrc name=src  is-live=true ! h264parse config-interval=-1 ! qcodec2h264dec ! video/x-raw,format=NV12 ! "
        "appsink name=sink emit-signals=true", nullptr);

    m_appsrc = gst_bin_get_by_name(GST_BIN(m_pipeline), "src");
    m_appsink = gst_bin_get_by_name(GST_BIN(m_pipeline), "sink");

    // set appsrc caps
    GstCaps *caps = gst_caps_new_simple("video/x-h264",
                                        "stream-format", G_TYPE_STRING, "byte-stream",
                                        "alignment", G_TYPE_STRING, "au",
                                        nullptr);
    gst_app_src_set_caps(GST_APP_SRC(m_appsrc), caps);
    gst_caps_unref(caps);
    g_object_set(m_appsrc,
                 "block", FALSE,
                 "do-timestamp", TRUE,
                 nullptr);

    // set appsink to use signal mode
    g_object_set(m_appsink, "emit-signals", TRUE, nullptr);
    g_signal_connect(m_appsink, "new-sample", G_CALLBACK(GstDecoderThread::onNewSample), this);

    GstStateChangeReturn ret = gst_element_set_state(m_pipeline, GST_STATE_PLAYING);
    if (ret == GST_STATE_CHANGE_FAILURE) {
        qWarning() << "Pipeline failed to start";
        return false;
    }
    if(!m_decodeDataY || !m_decodeDataUV){
        m_frameSize = m_width * m_height * 3 / 2; // NV12 SIZE
        
        m_decodeDataY = new QByteArray(m_width * m_height, Qt::Initialization::Uninitialized);
        m_decodeDataUV = new QByteArray(m_width * m_height / 2, Qt::Initialization::Uninitialized);
        connect(this, &GstDecoderThread::decodeFrame, this, &GstDecoderThread::onDecodeFrame, Qt::QueuedConnection);
        connect(this, &GstDecoderThread::decodeFrameYUV, this, &GstDecoderThread::onDecodeFrameYUV, Qt::QueuedConnection);
    }
    m_pipelineActive = true;
    
    return true;
}

void GstDecoderThread::restartPipeline()
{
    qDebug() << "Restarting GStreamer pipeline...";
    m_pipelineActive = false; // Prevent push during shutdown

    if (m_pipeline) {
        gst_element_send_event(m_pipeline, gst_event_new_eos());
        gst_element_set_state(m_pipeline, GST_STATE_NULL);
        gst_object_unref(m_appsrc);
        gst_object_unref(m_appsink);
        gst_object_unref(m_pipeline);
        m_pipeline = nullptr;
        m_appsrc = nullptr;
        m_appsink = nullptr;
    }

    createPipeLine(); // Will reset m_pipelineActive = true if success
}

void GstDecoderThread::createWebSocketClient()
{
    m_webSocketClient = new WebSocketClient(m_url, this);
    connect(m_webSocketClient, &WebSocketClient::recieveByteArray, this, &GstDecoderThread::enqueueEncodedData, Qt::QueuedConnection);
    connect(this, &GstDecoderThread::sendTouchEvent, m_webSocketClient, &WebSocketClient::onSendTouchEvent, Qt::QueuedConnection);
}

void GstDecoderThread::initialize()
{
    if(createPipeLine()){
        createWebSocketClient();

        m_restartTimer = new QTimer(this);
        connect(m_restartTimer, &QTimer::timeout, this, &GstDecoderThread::restartPipeline);
        m_restartTimer->start(60 * 60 * 1000);
    }
}
