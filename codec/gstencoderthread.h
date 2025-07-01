#ifndef GSTENCODERTHREAD_H
#define GSTENCODERTHREAD_H

#include <QObject>
#include <gst/gst.h>
#include <gst/app/gstappsrc.h>
#include <gst/app/gstappsink.h>
#include <QImage>
#include <QDebug>
#include <QSize>
#include <QThread>
#include "websocketserver.h"
#include "interface/touchmapper.h"

class GstEncoder;
class GstEncoderThread : public QObject
{
    Q_OBJECT
public:
    explicit GstEncoderThread(GstEncoder* mainEncoder, int w, int h, quint16 port, QObject *parent = nullptr);
    ~GstEncoderThread();

public slots:
    void enqueueImage(const QImage &image);
    void onSendTouchEvent(const QByteArray& json);

signals:
    void encodedFrame(QByteArray data);
    void sendTouchEvent(QList<TouchMapper::MotionEvent> event);

private:
    GstElement *m_pipeline = nullptr;
    GstElement *m_appsrc = nullptr;
    GstElement *m_appsink = nullptr;
    int m_width = 960;
    int m_height = 540;
    quint16 m_port = 50000;
    quint8 *m_frameData = nullptr;
    gsize m_frameSize = 0;
    WebSocketServer *m_webSocketServer = nullptr;
    QThread* m_thread = nullptr;
    GstEncoder* m_mainEncoder = nullptr;

private:
    static GstFlowReturn onNewSample(GstAppSink *sink, gpointer user_data);
    void createPipeLine();
    void createWebSocketServer();

private slots:
    void initialize();
};

#endif // GSTENCODERTHREAD_H
