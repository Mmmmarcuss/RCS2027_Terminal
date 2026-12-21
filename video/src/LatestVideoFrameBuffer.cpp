// 用途：同步最新帧的替换和读取。
// 开发说明：旧帧在锁释放后析构，避免在锁内释放大块内存。
#include "terminal/video/LatestVideoFrameBuffer.h"

namespace terminal::video {
void LatestVideoFrameBuffer::publish(SharedVideoFrame frame) {
    std::lock_guard lock(mutex_);
    latestFrame_.swap(frame);
}

SharedVideoFrame LatestVideoFrameBuffer::latestFrame() const {
    std::lock_guard lock(mutex_);
    return latestFrame_;
}
}
