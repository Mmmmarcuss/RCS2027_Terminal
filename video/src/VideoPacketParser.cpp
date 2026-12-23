// VideoPacketParser 实现，使用本机单调时钟，独立于 MQTT。
#include "terminal/video/VideoPacketParser.h"
#include <QtEndian>
namespace terminal::video {
std::optional<VideoFragment> parseVideoPacket(const QByteArray& data) {
    if (data.size() <= headerBytes || data.size() > headerBytes + payloadLimit) return {};
    const auto p = data.constData();
    VideoFragment f{qFromBigEndian<quint16>(p), qFromBigEndian<quint16>(p+2),
                    qFromBigEndian<quint32>(p+4), data.mid(headerBytes)};
    if (f.total < f.payload.size() || f.index > f.total) return {};
    return f;
}
}
