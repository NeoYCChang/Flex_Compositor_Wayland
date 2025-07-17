#include "viewswitch.h"


ViewSwitch::ViewSwitch(QString name, int id, QList<iSource*> sourceList, QList<int> channels, QObject *parent)
    :e_name(name), e_id(id), m_sourceList(sourceList), m_channels(channels)
{
    switchToChannel(0);
}

ViewSwitch::~ViewSwitch()
{

}

QSurfaceFormat ViewSwitch::getFormat()
{
    if(m_nowChannel < m_sourceList.count()){
        return m_sourceList[m_nowChannel]->getFormat();
    }
    else{
        return m_sourceList[0]->getFormat();
    }
}

QSurface *ViewSwitch::getSurface()
{
    if(m_nowChannel < m_sourceList.count()){
        return m_sourceList[m_nowChannel]->getSurface();
    }
    else{
        return m_sourceList[0]->getSurface();
    }
}

QSize ViewSwitch::getSize()
{
    if(m_nowChannel < m_sourceList.count()){
        return m_sourceList[m_nowChannel]->getSize();
    }
    else{
        return m_sourceList[0]->getSize();
    }
}

QList<GLuint> ViewSwitch::getTextures()
{
    if(m_nowChannel < m_sourceList.count()){
        return m_sourceList[m_nowChannel]->getTextures();
    }
    else{
        return m_sourceList[0]->getTextures();
    }
}

GLuint ViewSwitch::getEGLTexture()
{
    if(m_nowChannel < m_sourceList.count()){
        return m_sourceList[m_nowChannel]->getEGLTexture();
    }
    else{
        return m_sourceList[0]->getEGLTexture();
    }
}

void ViewSwitch::injectMotionEvent(QList<TouchMapper::MotionEvent> event)
{
    if(m_nowChannel < m_sourceList.count()){
        m_sourceList[m_nowChannel]->injectMotionEvent(event);
    }
    else{
        m_sourceList[0]->injectMotionEvent(event);
    }
}

bool ViewSwitch::switchToChannel(int channel)
{
    int nowChannel = getChannelIndex(channel);
    if(nowChannel < m_sourceList.count()){
        changeRenderPath(m_sourceList[m_nowChannel], m_sourceList[nowChannel]);
        emit requestUpdate();
        m_nowChannel = nowChannel;
        return true;
    }
    return false;
}

int ViewSwitch::getChannelIndex(int channel)
{
    int nowChannel = 0;
    for (int i = 0; i< m_channels.count(); i++) {
        if (m_channels[i] == channel) {

            nowChannel = i;
            break;
        }
    }
    return nowChannel;
}

void ViewSwitch::changeRenderPath(iSource *oldSource, iSource *newSource)
{
    if (Compositor *compositor = dynamic_cast<Compositor *>(oldSource)) {
        disconnect(compositor, &Compositor::requestUpdate, this, &ViewSwitch::onRender_finish);
    } else if(GstDecoder *gstDecoder = dynamic_cast<GstDecoder *>(oldSource)){
        disconnect(gstDecoder, &GstDecoder::requestUpdate, this, &ViewSwitch::onRender_finish);
    }

    if (Compositor *compositor = dynamic_cast<Compositor *>(newSource)) {
        connect(compositor, &Compositor::requestUpdate, this, &ViewSwitch::onRender_finish, Qt::QueuedConnection);
    } else if(GstDecoder *gstDecoder = dynamic_cast<GstDecoder *>(newSource)){
        connect(gstDecoder, &GstDecoder::requestUpdate, this, &ViewSwitch::onRender_finish, Qt::QueuedConnection);
    }
}

void ViewSwitch::onRender_finish()
{
    emit requestUpdate();
}
