// 用途：跨线程共享最近一帧，读取后仍可重复显示。
// 开发说明：只交换只读引用，像素的寿命由最后一个读者决定。
#pragma once
#include "terminal/VideoTypes.h"
#include <mutex>

namespace terminal::video {
class LatestVideoFrameBuffer {
public:
    void publish(SharedVideoFrame frame);
    SharedVideoFrame latestFrame() const;
    void clear() { publish({}); }
private:
    mutable std::mutex mutex_;
    SharedVideoFrame latestFrame_;
};
}
