// VideoUdpReceiver 接口，按图传协议第 2 章处理独立 UDP 码流。
#pragma once
#include <QUdpSocket>
#include "VideoFrameReassembler.h"
namespace terminal::video {
class VideoUdpReceiver {
    QUdpSocket socket_;
    VideoFrameReassembler assembler_;
public:
    bool listen(quint16 port);
    QByteArray receive();
    qint64 lastPacketMs = -1;
    quint64 invalid = 0;
    quint64 discarded() const { return assembler_.discarded; }
};
}
