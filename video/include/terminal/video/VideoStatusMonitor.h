// 用途：统计本地播放的解码速率和每帧编解码器耗时。
// 开发说明：每次播放创建一个实例，只在解码线程使用。
#pragma once
#include "terminal/VideoTypes.h"

namespace terminal::video {
class VideoStatusMonitor {
public:
    void recordDecode(const VideoFrameTiming& timing, VideoStreamStatus& status);
private:
    std::optional<MonotonicTimePoint> windowStart_;
    std::uint64_t frameCount_ = 0;
    std::chrono::nanoseconds totalDecodeTime_{};
};
}
