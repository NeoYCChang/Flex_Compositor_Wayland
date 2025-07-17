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
#include "interface/cmdprotocol.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include "filter/viewswitch.h"
#include "filter/viewmux.h"
#include "cmd_controller/cmdcontroller.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    //QCoreApplication::setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents, true);
    QCoreApplication::setAttribute(Qt::AA_SynthesizeTouchForUnhandledMouseEvents, true);


   Compositor compositor0("orin-0", 0, "orin-0", 1920, 1080);
   Compositor compositor1("orin-1", 1, "orin-1", 1920, 1080);
   Compositor compositor2("orin-2", 2, "orin-2", 1920, 1080);

   QProcessEnvironment baseEnv = QProcessEnvironment::systemEnvironment();

   QString program = "/home/auo/Downloads/qt/build-Smallpaint-Desktop-Debug/Smallpaint";

   QStringList displays = { "orin-0", "orin-1", "orin-2" };
   QStringList names = { "app-0", "app-1", "app-2" };

   for (int i = 0; i < displays.size(); ++i) {
       QProcessEnvironment env = baseEnv;
       env.insert("QT_QPA_PLATFORM", "wayland");
       env.insert("WAYLAND_DISPLAY", displays[i]);

       QStringList arguments;
       arguments << names[i];

       QProcess *process = new QProcess();
       process->setProcessEnvironment(env);
       process->start(program, arguments);
       if (!process->waitForStarted(1000)) {
           qDebug() << "Failed to start" << names[i];
           QByteArray err = process->readAllStandardError();
           if (!err.isEmpty()) {
               qDebug() << "  ➤ stderr:" << err;
           } else {
               qDebug() << "  ➤ stderr: (empty)";
           }
       } else {
           qDebug() << "Started" << names[i] << "on display" << displays[i];
       }
       break;
   }

   QList<iSource*> sourcelist0;
   sourcelist0 << &compositor0 << &compositor1 << &compositor2;
   QList<int> channellist0;
   channellist0 << 1 << 2 << 3;
   ViewSwitch switcher0("switch-0",  0,  sourcelist0, channellist0);

   QList<iSource*> sourcelist1;
   sourcelist1 << &compositor0 << &compositor1 << &compositor2;
   QList<int> channellist1;
   channellist1 << 1 << 2 << 3;
   ViewSwitch switcher1("switch-1",  1,  sourcelist1, channellist1);

   QList<iSource*> sourcelist2;
   sourcelist2 << &compositor0 << &compositor1 << &compositor2;
   QList<int> channellist2;
   channellist2 << 1 << 2 << 3;
   ViewSwitch switcher2("switch-2",  2,  sourcelist2, channellist2);

   QList<iSource*> sourcelist3;
   sourcelist3 << &compositor0 << &compositor1 << &compositor2;
   QList<int> channellist3;
   channellist3 << 1 << 2 << 3;
   ViewSwitch switcher3("switch-3",  3,  sourcelist3, channellist3);
   QList<ViewSwitch*> switchers;
   switchers << &switcher0 << &switcher1 << &switcher2 << &switcher3;

   GstEncoder encoder0("sa8295-phud-encoder", 0, &switcher0, QRect(0,0,1920,1080), 1920, 1080, 50000);
   GstEncoder encoder1("sa8295-cid-encoder", 1, &switcher1, QRect(0,0,1920,1080), 1920, 1080, 50001);
   GstEncoder encoder2("rcar-left-rear", 2, &switcher2, QRect(0,0,1920,1080), 1920, 1080, 50002);
   GstEncoder encoder3("rcar-right-rear", 3, &switcher3, QRect(0,0,1920,1080), 1920, 1080, 50003);

   QList<int> muxChannellist;
   muxChannellist << 1 << 2 << 3 << 4;
   ViewMux mux("mux", 0, switchers, muxChannellist);

   //GstDecoder decoder("gst", 0, 1920, 1080, "127.0.0.1", 50000);

   DisplayView display0("displayview",0, &compositor0, QRect(0,0,1920,1080));
   display0.setPosition(0,0);
   display0.resize(192, 108);
   display0.show();

   DisplayView display1("displayview",1, &compositor1, QRect(0,0,1920,1080));
   display1.setPosition(0,250);
   display1.resize(192, 108);
   display1.show();

   DisplayView display2("displayview",2, &compositor2, QRect(0,0,1920,1080));
   display2.setPosition(0,450);
   display2.resize(192, 108);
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
    CmdController cmdController;
    cmdController.setCallback([&switchers, &mux](CmdProtocol::JsonRoot* jr){
       if(jr != nullptr){
           if(jr->type == CmdProtocol::JsonType::Request){
               CmdProtocol::jsonRequest *jsonRequest = static_cast<CmdProtocol::jsonRequest *>(jr);
               qDebug()<<"sourceSwitchers"<<jsonRequest->sourceSwitchers.length();
               qDebug()<<"sourceMuxs"<<jsonRequest->sourceMuxs.length();
               for(CmdProtocol::SourceSwitcher& ss : jsonRequest->sourceSwitchers){
                    for(ViewSwitch* sw : switchers){
                        qDebug()<<sw->getID()<<sw->getID()<<ss.channel;
                       if(ss.id == sw->getID()){
                            sw->switchToChannel(ss.channel);
                       }
                    }
               }
               for(CmdProtocol::SourceMux& sMux : jsonRequest->sourceMuxs){
                   qDebug()<< sMux.sourceChannel<< sMux.sinkChannel;
                   mux.switchMux(sMux.sourceChannel, sMux.sinkChannel);
               }

           }
       }
    });

    return app.exec();
}
