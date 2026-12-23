// 每个 UDP 报文独立写入大端头，分片从零编号。
#include "VideoPacketSender.h"
#include "terminal/video/VideoPacketTypes.h"
#include <QtEndian>
#include <algorithm>
bool sendVideoFrame(QUdpSocket& socket, quint16 id, const char* data, int size) {
    using namespace terminal::video;
    if(size<=0 || size>4194304) return false;
    quint16 index=0;
    for(int offset=0;offset<size;offset+=payloadLimit) {
        QByteArray packet(headerBytes,Qt::Uninitialized);
        qToBigEndian(id,packet.data());
        qToBigEndian(index++,packet.data()+2);
        qToBigEndian(quint32(size),packet.data()+4);
        packet.append(data+offset,std::min(payloadLimit,size-offset));
        if(socket.writeDatagram(packet,QHostAddress::LocalHost,3334)!=packet.size()) return false;
    }
    return true;
}
