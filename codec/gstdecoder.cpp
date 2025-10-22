#include "gstdecoder.h"

GstDecoder::GstDecoder(QString name, int id,  int w, int h, QString ip, quint16 port)
    : e_name(name), e_id(id),  m_width(w), m_height(h), m_ip(ip), m_port(port)
{
    initialize();
}

GstDecoder::~GstDecoder()
{
    delete m_offscreenSurface;
    //delete m_eglCompositorTexture;
    delete m_eglCompositorTexture_nv12;
    delete m_gstDecoderThread;
}

QSurfaceFormat GstDecoder::getFormat()
{
    return m_offscreenSurface->requestedFormat();
}

QSurface *GstDecoder::getSurface()
{
    return m_offscreenSurface;
}

QSize GstDecoder::getSize()
{
    return QSize(m_width, m_height);
}

QList<GLuint> GstDecoder::getTextures()
{
    if(!m_TexY){
        m_TexY = new QOpenGLTexture(QOpenGLTexture::Target2D);
        m_TexY->setFormat(QOpenGLTexture::R8_UNorm);
        m_TexY->setSize(m_width, m_height);
        m_TexY->allocateStorage();
    }
    if(!m_TexUV){
        m_TexUV = new QOpenGLTexture(QOpenGLTexture::Target2D);
        m_TexUV->setFormat(QOpenGLTexture::RG8_UNorm);
        m_TexUV->setSize(m_width/2, m_height/2);
        m_TexUV->allocateStorage();
    }
    m_gstDecoderThread->fillTexturData(m_TexY, m_TexUV);
    QList<GLuint> list;
    list << m_TexY->textureId() << m_TexUV->textureId();
    return list;
}

GLuint GstDecoder::getEGLTexture()
{
    //return m_eglCompositorTexture->getTextureID();
    return m_eglCompositorTexture_nv12->getTextureID();
}

void GstDecoder::sendTouchEvent(QList<TouchMapper::MotionEvent> event)
{
    //QList<TouchMapper::MotionEvent> new_event(event);
    emit sendTouchEventThread(event);
}

void GstDecoder::createGstDecoderThread()
{
    m_gstDecoderThread = new GstDecoderThread(m_width, m_height, m_ip, m_port);
    connect(m_gstDecoderThread, &GstDecoderThread::triggerRender, this, &GstDecoder::onTriggerRender, Qt::QueuedConnection);
    connect(this,
            static_cast<void (GstDecoder::*)(QList<TouchMapper::MotionEvent>)>(&GstDecoder::sendTouchEventThread),
            m_gstDecoderThread,
            &GstDecoderThread::onSendTouchEvent,
            Qt::QueuedConnection);
}

void GstDecoder::createOffscreenSurface()
{
    m_offscreenSurface = new QOffscreenSurface;
    m_offscreenSurface->setFormat(EGLHelper::context()->format());
    m_offscreenSurface->create();
}

void GstDecoder::createRender()
{
    // m_eglCompositorTexture = new EGLCompositorTexture(this, EGLHelper::context());
    // connect(m_eglCompositorTexture, &EGLCompositorTexture::render_finish, this, &GstDecoder::onRender_finish);
    m_eglCompositorTexture_nv12 = new EGLCompositorTexture_NV12(this, EGLHelper::context());
    connect(m_eglCompositorTexture_nv12, &EGLCompositorTexture_NV12::render_finish, this, &GstDecoder::onRender_finish);
}

void GstDecoder::onRender_finish()
{
    emit requestUpdate();
}

void GstDecoder::initialize()
{
    createGstDecoderThread();
    createOffscreenSurface();
    createRender();
}

void GstDecoder::onTriggerRender()
{
    //m_eglCompositorTexture->render_async();
    m_eglCompositorTexture_nv12->render_async();
}

