// 图传线格式常量和解析结果。字段为主机字节序。
#pragma once
#include <QByteArray>
namespace terminal::video {
constexpr int headerBytes = 8, payloadLimit = 1392;
struct VideoFragment {
    quint16 frameId, index;
    quint32 total;
    QByteArray payload;
};
}
