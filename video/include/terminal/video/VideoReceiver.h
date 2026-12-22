// 用途：在后台读取本地视频，对外提供主视频流。
// 开发说明：启动和停止由主线程串行调用，工作线程回调只发通知。
#pragma once
#include "LatestVideoFrameBuffer.h"
#include "terminal/interfaces/IVideoFrameSource.h"
#include <atomic>
#include <thread>
#include <condition_variable>

struct ID3D11Device;
namespace terminal::video {
class VideoReceiver final : public IVideoFrameSource {
public:
    ~VideoReceiver() override;
    void startFile(std::string path, std::shared_ptr<ID3D11Device> device = {});
    void stop();
    SharedVideoFrame latestFrame(const VideoStreamId& streamId) const override;
    VideoStreamStatus status(const VideoStreamId& streamId) const override;
    void setCallbacks(VideoCallbacks callbacks) override;
private:
    void decodeFile(std::string path);
    void publishStatus(const VideoStreamStatus& status, bool newFrame = false);
    std::shared_ptr<ID3D11Device> device_;
    LatestVideoFrameBuffer frameBuffer_;
    mutable std::mutex mutex_;
    VideoCallbacks callbacks_;
    VideoStreamStatus status_;
    std::atomic<bool> stopRequested_{false};
    std::condition_variable playbackWake_;
    std::thread decoderThread_;
};
}
