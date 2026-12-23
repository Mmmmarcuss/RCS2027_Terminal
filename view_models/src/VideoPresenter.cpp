// 用途：合并连续到达的视频通知。
// 开发说明：事件队列只保留刷新请求，执行时再读取最新帧。
#include "terminal/view_models/VideoPresenter.h"

namespace terminal::view_models {
VideoPresenter::VideoPresenter(IVideoFrameSource& source) : source_(source) {
    source_.setCallbacks({[this](const VideoStreamId&) { requestRefresh(); },
                          [this](const VideoStreamStatus&) { requestRefresh(); }});
}

QString VideoPresenter::statisticsText() const {
    return QStringLiteral("解码 %1 FPS · 显示 %2 FPS\n平均解码 %3 ms · 超时丢弃 %4 帧")
        .arg(playbackStatus_.decodedFramesPerSecond, 0, 'f', 1)
        .arg(displayFps_, 0, 'f', 1)
        .arg(playbackStatus_.averageDecodeMs, 0, 'f', 2)
        .arg(playbackStatus_.discardedFrames);
}

void VideoPresenter::recordPresentation(std::uint64_t number, MonotonicTimePoint at) {
    if (lastDisplayedFrame_ == number) return;
    lastDisplayedFrame_ = number;
    if (!displayWindowStart_) {
        displayWindowStart_ = at;
        return;
    }
    ++displayedIntervals_;
    const double seconds = std::chrono::duration<double>(at - *displayWindowStart_).count();
    if (seconds >= 1 || (seconds >= 0.2 && displayFps_ == 0)) {
        displayFps_ = displayedIntervals_ / seconds;
        displayedIntervals_ = 0;
        displayWindowStart_ = at;
        emit statisticsChanged();
    }
}

void VideoPresenter::requestRefresh() {
    if (refreshPending_.exchange(true)) return;
    QMetaObject::invokeMethod(this, [this] {
        refreshPending_ = false;
        const auto status = source_.status({"main"});
        const bool changed = status.decodedFramesPerSecond != playbackStatus_.decodedFramesPerSecond
            || status.averageDecodeMs != playbackStatus_.averageDecodeMs
            || status.discardedFrames != playbackStatus_.discardedFrames;
        playbackStatus_ = status;
        if (changed) emit statisticsChanged();
        frame_ = source_.latestFrame({"main"});
        if (status.lastError)
            statusText_ = QStringLiteral("播放失败 · ") + QString::fromStdString(status.lastError->message);
        else if (status.state == VideoPlaybackState::Stalled)
            statusText_ = QStringLiteral("图传中断 · 等待视频恢复");
        else if (!frame_)
            statusText_ = QStringLiteral("等待视频");
        else
            statusText_ = (status.state == VideoPlaybackState::Unavailable
                ? QStringLiteral("播放结束") : QStringLiteral("播放中"))
                + QStringLiteral(" · %1 × %2 · 第 %3 帧")
                    .arg(frame_->widthPixels).arg(frame_->heightPixels).arg(frame_->frameNumber);
        emit videoChanged();
    }, Qt::QueuedConnection);
}
}
