// VideoPacketParser 接口，按图传协议第 2 章处理独立 UDP 码流。
#pragma once
#include "VideoPacketTypes.h"
#include <optional>
namespace terminal::video {
std::optional<VideoFragment> parseVideoPacket(const QByteArray& data);
}
