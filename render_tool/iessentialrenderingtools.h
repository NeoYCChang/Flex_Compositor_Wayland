#ifndef IESSENTIALRENDERINGTOOLS_H
#define IESSENTIALRENDERINGTOOLS_H
#include <QSurface>
#include <QSurfaceFormat>
#include <QSize>
#include <QList>
#include <QOpenGLContext>
#include "isource.h"
#include "egl_function/eglhelper.h"
#include "interface/element.h"

class iEssentialRenderingTools: iElement
{
public:
    virtual ~iEssentialRenderingTools() = default;
    virtual QSurfaceFormat getFormat() = 0;
    virtual QSurface* getSurface() = 0;
    virtual QSize getSize() = 0;
    virtual EGLHelper::TextureCropSize* getTextureCropSize() = 0;
    virtual iSource* getSource() = 0;
};

#endif // IESSENTIALRENDERINGTOOLS_H
