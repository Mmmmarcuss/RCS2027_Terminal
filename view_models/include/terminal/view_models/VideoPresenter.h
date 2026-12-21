// 用途：将后台视频通知转换为界面线程的帧和状态文字。
// 开发说明：源必须比展示对象长寿，销毁展示对象前先停止工作线程。
#pragma once
#include "terminal/interfaces/IVideoFrameSource.h"
#include <QObject>
#include <atomic>

namespace terminal::view_models {
class VideoPresenter : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString statusText READ statusText NOTIFY videoChanged)
    Q_PROPERTY(QString statisticsText READ statisticsText NOTIFY statisticsChanged)
public:
    void recordPresentation(std::uint64_t number, MonotonicTimePoint at);
    QString statisticsText() const;
    explicit VideoPresenter(IVideoFrameSource& source);
    SharedVideoFrame frame() const { return frame_; }
    QString statusText() const { return statusText_; }
signals:
    void videoChanged();
    void statisticsChanged();
private:
    void requestRefresh();
    IVideoFrameSource& source_;
    std::atomic<bool> refreshPending_{false};
    SharedVideoFrame frame_;
    VideoStreamStatus playbackStatus_;
    std::optional<MonotonicTimePoint> displayWindowStart_;
    std::uint64_t lastDisplayedFrame_ = 0;
    int displayedIntervals_ = 0;
    double displayFps_ = 0;
    QString statusText_ = QStringLiteral("等待视频");
};
}
