#ifndef VIEWSWITCH_H
#define VIEWSWITCH_H

#include <QObject>
#include "render_tool/compositor.h"
#include "codec/gstdecoder.h"

class ViewSwitch : public QObject, public iSource
{
    Q_OBJECT
public:
    explicit ViewSwitch(QString name, int id, QList<iSource*> sourceList, QList<int> channels, QObject *parent = nullptr);
    ~ViewSwitch();

signals:
    void requestUpdate();

//iSource
public:
    QSurfaceFormat getFormat() override;
    QSurface* getSurface() override;
    QSize getSize() override;
    QList<GLuint> getTextures() override;
    GLuint getEGLTexture() override;
    void injectMotionEvent(QList<TouchMapper::MotionEvent> event) override;
    int getID() override{
        return e_id;
    };
    QString getName() override{
        return e_name;
    };

public:
    bool switchToChannel(int channel);

private:
    QString e_name = "";
    int  e_id = 0;
    QList<iSource*> m_sourceList;
    int m_nowChannel = 0;
    QList<int> m_channels;

private:
    int getChannelIndex(int channel);
    void changeRenderPath(iSource* oldSource, iSource* newSource);

private slots:
    void onRender_finish();


};

#endif // VIEWSWITCH_H
