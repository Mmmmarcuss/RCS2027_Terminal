/**
 * 文件用途：规定显示模块从哪里取得最新一张已解码画面和视频状态。
 * 举个例子：latestFrame取得指定视频流的最新帧；status读取状态；回调提示有新画面可取。
 * 谁来使用：视频模块实现这个接口，显示模块通过它取图，不需要了解UDP和FFmpeg。
 * 开发时注意：没有可用帧时允许返回空指针；跨线程读帧必须安全，通知后取最新帧，不无限积压旧帧。
 */
#pragma once
#include "../VideoTypes.h"
#include <functional>

namespace terminal {
struct VideoCallbacks {
    std::function<void(const VideoStreamId&)> frameAvailable;
    std::function<void(const VideoStreamStatus&)> statusChanged;
};
class IVideoFrameSource {
public:
    virtual ~IVideoFrameSource() = default;
    virtual SharedVideoFrame latestFrame(const VideoStreamId& streamId) const = 0;
    virtual VideoStreamStatus status(const VideoStreamId& streamId) const = 0;
    virtual void setCallbacks(VideoCallbacks callbacks) = 0;
};
}
