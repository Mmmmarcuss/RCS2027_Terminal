// FFmpeg 切分裸码流，按 60 FPS 发送。
#include "VideoStreamSimulator.h"
#include "VideoPacketSender.h"
#include <QDebug>
#include <chrono>
#include <thread>
extern "C" {
#include <libavformat/avformat.h>
}
int simulateVideo(const char* path) {
    AVFormatContext* input=nullptr;
    if(avformat_open_input(&input,path,nullptr,nullptr)<0) return 1;
    QUdpSocket socket;
    auto packet=av_packet_alloc();
    int count=0;
    int result=-1;
    if(packet && QByteArray(input->iformat->name)=="hevc" && avformat_find_stream_info(input,nullptr)>=0) {
        auto start=std::chrono::steady_clock::now();
        while((result=av_read_frame(input,packet))>=0) {
            std::this_thread::sleep_until(start+std::chrono::microseconds(count*1000000LL/60));
            if(!sendVideoFrame(socket,quint16(count),reinterpret_cast<char*>(packet->data),packet->size)) break;
            ++count;
            av_packet_unref(packet);
        }
    }
    av_packet_free(&packet);
    avformat_close_input(&input);
    qInfo()<<"Sent frames:"<<count;
    return count && result==AVERROR_EOF ? 0 : 1;
}
