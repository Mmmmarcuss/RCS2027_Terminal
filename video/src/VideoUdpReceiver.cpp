// VideoUdpReceiver 实现，使用本机单调时钟，独立于 MQTT。
#include "terminal/video/VideoUdpReceiver.h"
#include "terminal/video/VideoPacketParser.h"
#include <chrono>
#include <QVariant>
namespace terminal::video {
bool VideoUdpReceiver::listen(quint16 port) {
    if(!socket_.bind(QHostAddress::AnyIPv4,port,QUdpSocket::DontShareAddress)) return false;
    socket_.setSocketOption(QAbstractSocket::ReceiveBufferSizeSocketOption,4194304);
    return true;
}
QByteArray VideoUdpReceiver::receive() {
    using namespace std::chrono;
    if(!socket_.hasPendingDatagrams()) socket_.waitForReadyRead(10);
    const auto now=duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    assembler_.expire(now);
    if(!socket_.hasPendingDatagrams()) return {};
    QByteArray data(1401,Qt::Uninitialized);
    auto size=socket_.readDatagram(data.data(),data.size());
    if(size<=0) { ++invalid; return {}; }
    data.resize(size);
    auto part=parseVideoPacket(data);
    if(!part) { ++invalid; return {}; }
    if(lastPacketMs>=0 && now-lastPacketMs>1000) {
        const auto count=assembler_.discarded;
        assembler_=VideoFrameReassembler{};
        assembler_.discarded=count;
    }
    lastPacketMs=now;
    return assembler_.accept(*part,now);
}
}
