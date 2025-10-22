/****************************************************************************
**
** Copyright (C) 2017 The Qt Company Ltd.
** Contact: https://www.qt.io/licensing/
**
** This file is part of the examples of the Qt Wayland module
**
** $QT_BEGIN_LICENSE:BSD$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** BSD License Usage
** Alternatively, you may use this file under the terms of the BSD license
** as follows:
**
** "Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are
** met:
**   * Redistributions of source code must retain the above copyright
**     notice, this list of conditions and the following disclaimer.
**   * Redistributions in binary form must reproduce the above copyright
**     notice, this list of conditions and the following disclaimer in
**     the documentation and/or other materials provided with the
**     distribution.
**   * Neither the name of The Qt Company Ltd nor the names of its
**     contributors may be used to endorse or promote products derived
**     from this software without specific prior written permission.
**
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
** "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
** LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
** A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
** OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
** DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
** THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
** (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
** OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE."
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include <QGuiApplication>
#include "window.h"
#include "render_tool/compositor.h"
#include "render_tool/displayview.h"
#include "egl_function/eglhelper.h"
#include "codec/gstencoder.h"
#include "codec/gstdecoder.h"
#include <QTimer>
#include <QThread>
#include "interface/touchmapper.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QScreen>
#include "filter/viewswitch.h"
#include <auo_client.h>
#include <QtWaylandClient/private/qwaylandwindow_p.h>
#include <QTimer>
#include <QSurfaceFormat>

void setPosition(QWindow& win, int x, int y){
    QPlatformWindow *handle = win.handle();
    if(!handle){
        qDebug()<<"not have handle";
    }
    if (auto *waylandWindow = dynamic_cast<QtWaylandClient::QWaylandWindow *>(handle)) {
        struct wl_surface *surface = waylandWindow->wlSurface();
        QtWaylandClient::QWaylandDisplay * waylandDisplay = waylandWindow->display();
        struct wl_display *display = waylandDisplay->wl_display();
        struct auo_context *ctx = auo_client_init(display);
        if (ctx) {
            auo_client_set_position(ctx, surface, x, y);
            auo_client_destroy(ctx);
        }
        // use surface...
    }
    else{
        qDebug()<<"can't convert to QWaylandWindow";
    }
}

int main(int argc, char *argv[])
{
    QSurfaceFormat format;
    format.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(format);
    QGuiApplication app(argc, argv);
    //QCoreApplication::setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents, true);
    QCoreApplication::setAttribute(Qt::AA_SynthesizeTouchForUnhandledMouseEvents, true);

    Compositor compositor0("arhud-0", 0, "arhud-0", 3840, 1080);


    QProcessEnvironment baseEnv = QProcessEnvironment::systemEnvironment();

    QString program = "./mediaplayer";

    // QStringList displays = { "orin-0", "orin-1", "orin-2" };
    // QStringList names = { "app-0", "app-1", "app-2" };

    // for (int i = 0; i < displays.size(); ++i) {
    QProcessEnvironment env = baseEnv;
    env.insert("QT_QPA_PLATFORM", "wayland");
    env.insert("WAYLAND_DISPLAY", "arhud-0");

    QStringList arguments;
    //arguments << names[i];

    QProcess *process = new QProcess();
    process->setProcessEnvironment(env);
    process->start(program, arguments);
    if (!process->waitForStarted(1000)) {
        //qDebug() << "Failed to start" << names[i];
        QByteArray err = process->readAllStandardError();
        if (!err.isEmpty()) {
            qDebug() << "  ➤ stderr:" << err;
        } else {
            qDebug() << "  ➤ stderr: (empty)";
        }
    } else {
        //qDebug() << "Started" << names[i] << "on display" << displays[i];
    }
    // }



    //GstDecoder decoder("gst", 0, 1920, 1080, "127.0.0.1", 50000);


    DisplayView display0("displayview0",0, &compositor0, QRect(0,0,3840,1080));
    display0.create();
    setPosition(display0, 0, 0);
    display0.resize(1843, 519);
    display0.show();

    DisplayView display1("displayview1",0, &compositor0, QRect(0,0,1920,1080));
    display1.create();
    display1.setFlags(Qt::FramelessWindowHint);
    setPosition(display1, 1920, 0);
    display1.resize(1920, 1080);
    display1.show();

    DisplayView display2("displayview2",0, &compositor0, QRect(1920,0,1920,1080));
    display2.create();
    display2.setFlags(Qt::FramelessWindowHint);
    setPosition(display2, 3840, 0);
    display2.resize(800, 468);
    display2.show();



    //window.show();

    //    EGLHelper::TextureCropSize* textureCropSize = new  EGLHelper::TextureCropSize{QSize(800, 600), QRect(0,0,800,600)};
    //    DisplayView display("displayview",0, &switcher0, QRect(0,0,1920,1080));
    //     display.setPosition(0,540);
    //display.resize(600, 500);
    //    display.show();
    // DisplayView display2("displayview",0, &compositor, QRect(0,0,960,540));
    // display2.setPosition(0,0);
    // display2.show();
    //    DisplayView display3("displayview",0, &compositor, QRect(960,0,960,540));
    //    display3.setPosition(960,0);
    //    display3.show();
    //    DisplayView display4("displayview",0, &compositor, QRect(960,540,960,540));
    //    display4.setPosition(960,540);
    //    display4.show();

    //QImage img = QImage("/home/yuchen/Downloads/long_journey/test.png").scaled(QSize(1920, 1080));
    // qDebug()<<img.size();

    //    DisplayView display2("displayview",0, &decoder, QRect(0,0,1920,1080));
    //    display2.setPosition(0,0);
    //    display2.show();
    //    QTimer *timer = new QTimer();
    //    QObject::connect(timer, &QTimer::timeout, [ &switcher0, &timer]() {
    //        static int count = 0;
    //        if (count < 500) {
    //            if(count % 2 == 0){
    //                switcher0.switchToChannel(1);
    //            }
    //            else{
    //                switcher0.switchToChannel(3);
    //            }
    //            count++;
    //        }
    //        else{
    //            timer->stop();
    //        }
    //    });
    //    timer->start(500);  // 每 500 毫秒發送一次

    QList<QScreen *> screens = QGuiApplication::screens();
    qDebug() << "Number of screens:" << screens.size();

    for (int i = 0; i < screens.size(); ++i) {
        QScreen *screen = screens[i];
        qDebug() << "Screen #" << i;
        qDebug() << "  Name:" << screen->name();
        qDebug() << "  Resolution:" << screen->size();
        qDebug() << "  Available geometry:" << screen->availableGeometry();
        qDebug() << "  DPI:" << screen->logicalDotsPerInch();
    }

    return app.exec();
}
