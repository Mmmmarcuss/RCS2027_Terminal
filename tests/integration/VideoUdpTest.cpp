// 验证分片边界，可选参数为模拟器路径和 HEVC 样本。
#include "terminal/video/VideoPacketParser.h"
#include "terminal/video/VideoFrameReassembler.h"
#include "terminal/video/VideoReceiver.h"
#include <QCoreApplication>
#include <QProcess>
#include <QThread>
#include <QDebug>
#include <iostream>
using namespace terminal::video;
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    VideoFrameReassembler a;
    auto f=parseVideoPacket(QByteArray::fromHex("ffff00010000000363"));
    if(!f || f->frameId!=65535 || parseVideoPacket(QByteArray(1401,'a')) ||
       parseVideoPacket("short") || !a.accept(*f,0).isEmpty() || !a.accept(*f,1).isEmpty() ||
       a.accept({65535,0,3,"ab"},2)!="abc" || a.accept({0,1,1,"x"},3)!="x" ||
       !a.accept({65535,1,1,"x"},4).isEmpty()) return 1;
    a.accept({1,0,2,"x"},5);
    a.expire(55);
    if(a.discarded!=1 || !a.accept({1,1,2,"y"},56).isEmpty()) return 2;
    // 为异常注入脚本提供同步采样接口，使用独立测试端口。
    if(argc==2 && app.arguments()[1]=="--probe") {
        VideoReceiver receiver;
        receiver.startUdp(43334);
        QThread::msleep(200);
        std::string request;
        while(std::getline(std::cin,request)) {
            auto status=receiver.status({"main"});
            auto frame=receiver.latestFrame({"main"});
            std::cout << (frame ? frame->frameNumber : 0) << " "
                      << (status.state==terminal::VideoPlaybackState::Stalled) << " "
                      << (status.state==terminal::VideoPlaybackState::Playing) << " "
                      << status.discardedFrames << " " << status.droppedPackets << " "
                      << status.averageDecodeMs << std::endl;
        }
        return 0;
    }
    if(argc!=3) return 0;
    VideoReceiver receiver;
    receiver.startUdp(3334);
    QThread::msleep(200);
    QProcess sender;
    sender.start(app.arguments()[1],{app.arguments()[2]});
    if(!sender.waitForStarted()) return 3;
    for(int i=0;i<100;++i) {
        QThread::msleep(100);
        auto frame=receiver.latestFrame({"main"});
        if(frame && frame->frameNumber>=60) {
            qInfo()<<frame->frameNumber<<frame->widthPixels<<frame->heightPixels;
            sender.kill();
            sender.waitForFinished();
            QThread::msleep(1500);
            return receiver.status({"main"}).state==terminal::VideoPlaybackState::Stalled ? 0 : 5;
        }
    }
    return 4;
}
