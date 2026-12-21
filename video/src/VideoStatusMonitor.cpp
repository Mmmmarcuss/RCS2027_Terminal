// 用途：按约一秒的窗口计算统计值，短片也提供首个窗口的结果。
// 开发说明：解码耗时只统计 FFmpeg 送包和取帧，排除等待和色彩转换。
#include "terminal/video/VideoStatusMonitor.h"

namespace terminal::video {
void VideoStatusMonitor::recordDecode(const VideoFrameTiming& timing, VideoStreamStatus& status) {
    const auto now = timing.decodedAt.value_or(std::chrono::steady_clock::now());
    status.lastDecodedAt = now;
    if (!windowStart_) windowStart_ = now;
    totalDecodeTime_ += timing.decodeTime;
    ++frameCount_;
    const double seconds = std::chrono::duration<double>(now - *windowStart_).count();
    if (seconds >= 1 || (seconds >= 0.2 && status.decodedFramesPerSecond == 0)) {
        status.decodedFramesPerSecond = (frameCount_ - 1) / seconds;
        status.averageDecodeMs = std::chrono::duration<double, std::milli>(totalDecodeTime_).count() / frameCount_;
        windowStart_ = now;
        frameCount_ = 1;
        totalDecodeTime_ = timing.decodeTime;
    }
}
}
