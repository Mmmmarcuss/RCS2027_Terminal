// VideoFrameReassembler 实现，使用本机单调时钟，独立于 MQTT。
#include "terminal/video/VideoFrameReassembler.h"
namespace terminal::video {
void VideoFrameReassembler::expire(qint64 now) {
    for(auto i=pending_.begin(); i!=pending_.end();) {
        if(now-i->second.start >= timeout_) { i=pending_.erase(i); ++discarded; }
        else ++i;
    }
}
QByteArray VideoFrameReassembler::accept(const VideoFragment& f, qint64 now) {
    expire(now);
    const auto id=f.frameId;
    if(last_ && (id==*last_ || quint16(id-*last_)>=32768)) return {};
    if(f.total>limit_ || f.payload.isEmpty()) { ++discarded; return {}; }
    if(pending_.size()>=8 && !pending_.count(id)) { ++discarded; return {}; }
    auto& frame=pending_.try_emplace(id,Pending{now,f.total}).first->second;
    auto reject=[&]{ pending_.erase(id); ++discarded; return QByteArray{}; };
    if(frame.total!=f.total) return reject();
    auto [it,added]=frame.parts.emplace(f.index,f.payload);
    if(!added) return it->second==f.payload ? QByteArray{} : reject();
    if(f.payload.size()>frame.total-frame.received) return reject();
    frame.received+=f.payload.size();
    if(frame.received<frame.total) return {};
    // 收齐才判断从零还是从一编号。
    unsigned next=frame.parts.begin()->first;
    if(next>1) return reject();
    QByteArray result;
    result.reserve(frame.total);
    for(auto& [index,bytes]:frame.parts) {
        if(index!=next++) return reject();
        result+=bytes;
    }
    pending_.erase(id);
    last_=id;
    return result;
}
}
