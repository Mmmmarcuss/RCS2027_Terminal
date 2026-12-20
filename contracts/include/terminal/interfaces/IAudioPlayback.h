/**
 * 文件用途：规定播报模块怎样请求播放声音、取消请求、静音并接收播放结果。
 * 举个例子：例如enqueue提交声音请求，观察函数收到排队、播放中、播放结束或失败的通知。
 * 谁来使用：具体音频播放类以后实现接口，事件模块不用直接控制播放器。
 * 开发时注意：它不判断比赛事件是否值得播报；优先级和去重规则在audio_announcements处理。
 */
#pragma once
#include "../AudioPlaybackTypes.h"
#include <functional>

namespace terminal {
class IAudioPlayback {
public:
    virtual ~IAudioPlayback() = default;
    virtual OperationStatus enqueue(const AudioPlaybackRequest& request) = 0;
    virtual OperationStatus cancel(const RequestId& requestId) = 0;
    virtual void setMuted(bool muted) = 0;
    virtual void setObserver(std::function<void(const AudioPlaybackUpdate&)> observer) = 0;
};
}
