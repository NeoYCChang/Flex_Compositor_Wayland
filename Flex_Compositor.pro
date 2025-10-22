QT += gui waylandcompositor websockets waylandclient-private

LIBS += -L ../../lib


HEADERS += \
    codec/gstdecoder.h \
    codec/gstdecoderthread.h \
    codec/gstencoder.h \
    codec/gstencoderthread.h \
    codec/websocketclient.h \
    codec/websocketserver.h \
    filter/viewswitch.h \
    interface/touchmapper.h \
    render_tool/compositor.h \
    egl_function/eglcompositortexture.h \
    egl_function/eglcompositortexture_nv12.h \
    egl_function/eglhelper.h \
    egl_function/eglrender.h \
    egl_function/auo_drawlib.h \
    render_tool/displayview.h \
    render_tool/iessentialrenderingtools.h \
    render_tool/isource.h \
    window.h \
    window_controller/extend_display.h

SOURCES += main.cpp \
    codec/gstdecoder.cpp \
    codec/gstdecoderthread.cpp \
    codec/gstencoder.cpp \
    codec/gstencoderthread.cpp \
    codec/websocketclient.cpp \
    codec/websocketserver.cpp \
    filter/viewswitch.cpp \
    render_tool/compositor.cpp \
    egl_function/eglcompositortexture.cpp \
    egl_function/eglcompositortexture_nv12.cpp \
    egl_function/eglhelper.cpp \
    egl_function/eglrender.cpp \
    render_tool/displayview.cpp \
    window.cpp \
    window_controller/extend_display.cpp

CONFIG += link_pkgconfig
PKGCONFIG += gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0

INCLUDEPATH += $$[QT_SYSROOT]/usr/include/weston
LIBS += -L$$[QT_SYSROOT]/usr/lib/weston -lauo_client -ldl

