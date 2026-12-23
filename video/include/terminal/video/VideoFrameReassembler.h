// VideoFrameReassembler 接口，按图传协议第 2 章处理独立 UDP 码流。
#pragma once
#include "VideoPacketTypes.h"
#include <map>
#include <optional>
namespace terminal::video {
class VideoFrameReassembler {
    struct Pending {
        qint64 start;
        quint32 total, received = 0;
        std::map<quint16,QByteArray> parts;
    };
    std::map<quint16,Pending> pending_;
    std::optional<quint16> last_;
    quint32 limit_;
    int timeout_;
public:
    explicit VideoFrameReassembler(quint32 limit = 4194304, int timeoutMs = 50)
        : limit_(limit), timeout_(timeoutMs) {}
    QByteArray accept(const VideoFragment& fragment, qint64 nowMs);
    void expire(qint64 nowMs);
    quint64 discarded = 0;
};
}
