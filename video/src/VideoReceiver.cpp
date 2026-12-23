// 用途：把解码器逐帧输出交给共享缓存。
// 开发说明：解码器仅由工作线程持有，正常结束保留末帧，显式停止清空。
#include "terminal/video/VideoReceiver.h"
#include "terminal/video/FfmpegVideoDecoder.h"

#include "terminal/video/VideoStatusMonitor.h"

#ifdef TERMINAL_HAS_FFMPEG
#include "terminal/video/VideoUdpReceiver.h"
#include <deque>
#endif
namespace terminal::video {
#ifdef TERMINAL_HAS_FFMPEG
void VideoReceiver::startUdp(unsigned short port) {
    stop();
    stopRequested_=false;
    decoderThread_=std::thread([this,port] {
        using namespace std::chrono;
        VideoStreamStatus current;
        current.streamId.value="main";
        current.state=VideoPlaybackState::Receiving;
        publishStatus(current);
        VideoUdpReceiver receiver;
        if(!receiver.listen(port)) {
            current.state=VideoPlaybackState::Fault;
            current.lastError=Error{OperationErrorCode::InvalidPayload,"UDP bind failed"};
            publishStatus(current);
            return;
        }
        std::mutex lock;
        std::condition_variable ready;
        std::deque<QByteArray> queue;
        std::thread decode([&] {
            FfmpegVideoDecoder decoder;
            VideoStatusMonitor monitor;
            auto last=steady_clock::now();
            while(!stopRequested_) {
                std::unique_lock guard(lock);
                ready.wait_for(guard,milliseconds(50),[&]{return stopRequested_ || !queue.empty();});
                if(stopRequested_) break;
                if(queue.empty()) {
                    if(current.lastAssembledAt && steady_clock::now()-last>seconds(1) && current.state!=VideoPlaybackState::Stalled) {
                        current.state=VideoPlaybackState::Stalled;
                        publishStatus(current);
                    }
                    continue;
                }
                auto data=std::move(queue.front());
                queue.pop_front();
                guard.unlock();
                if(!decoder.decodeHevc(data.constData(),int(data.size()),[&](SharedVideoFrame frame){
                    std::lock_guard hold(lock);
                    last=steady_clock::now();
                    current.state=VideoPlaybackState::Playing;
                    current.lastDecodedAt=frame->timing.decodedAt;
                    monitor.recordDecode(frame->timing,current);
                    frameBuffer_.publish(std::move(frame));
                    publishStatus(current,true);
                })) {
                    std::lock_guard hold(lock);
                    ++current.discardedFrames;
                }
            }
        });
        quint64 discarded=0;
        while(!stopRequested_) {
            auto frame=receiver.receive();
            std::lock_guard guard(lock);
            if(receiver.lastPacketMs>=0)
                current.lastPacketAt=steady_clock::time_point(milliseconds(receiver.lastPacketMs));
            current.droppedPackets=receiver.invalid;
            current.discardedFrames+=receiver.discarded()-discarded;
            discarded=receiver.discarded();
            if(frame.isEmpty()) continue;
            current.lastAssembledAt=steady_clock::now();
            if(queue.size()>=4) { queue.pop_front(); ++current.discardedFrames; }
            queue.push_back(std::move(frame));
            ready.notify_one();
        }
        ready.notify_one();
        decode.join();
    });
}
#endif
namespace {
// 只对本地文件限速。绝对截止时刻避免把解码耗时累加到每帧间隔中。
class FilePlaybackClock {
public:
    MonotonicTimePoint schedule(const VideoFrameTiming& timing) {
        using namespace std::chrono;
        const auto now = steady_clock::now();
        auto step = previousDuration_;
        if (previousPts_ && timing.presentationTime) {
            const auto delta = static_cast<long double>(timing.presentationTime->count())
                             - previousPts_->count();
            if (delta > 0 && delta <= 10000000) step = microseconds(static_cast<long long>(delta));
        }
        deadline_ = deadline_ ? *deadline_ + step : now;
        previousPts_ = timing.presentationTime;
        previousDuration_ = timing.frameDuration.count() > 0 && timing.frameDuration <= seconds(10)
            ? timing.frameDuration : microseconds(33333);
        return *deadline_;
    }
    std::chrono::microseconds duration() const { return previousDuration_; }
private:
    std::optional<MonotonicTimePoint> deadline_;
    std::optional<std::chrono::microseconds> previousPts_;
    std::chrono::microseconds previousDuration_{};
};
}
VideoReceiver::~VideoReceiver() {
    setCallbacks({});
    stop();
}

void VideoReceiver::startFile(std::string path) {
    stop();
    stopRequested_ = false;
    decoderThread_ = std::thread(&VideoReceiver::decodeFile, this, std::move(path));
}

void VideoReceiver::stop() {
    if (!decoderThread_.joinable()) return;
    {
        std::lock_guard lock(mutex_);
        stopRequested_ = true;
    }
    playbackWake_.notify_all();
    decoderThread_.join();
    frameBuffer_.clear();
    VideoStreamStatus stopped;
    stopped.streamId.value = "main";
    publishStatus(stopped);
}

SharedVideoFrame VideoReceiver::latestFrame(const VideoStreamId& streamId) const {
    return streamId.value == "main" ? frameBuffer_.latestFrame() : nullptr;
}

VideoStreamStatus VideoReceiver::status(const VideoStreamId& streamId) const {
    std::lock_guard lock(mutex_);
    if (streamId.value == status_.streamId.value) return status_;
    VideoStreamStatus unavailable;
    unavailable.streamId = streamId;
    return unavailable;
}

void VideoReceiver::setCallbacks(VideoCallbacks callbacks) {
    std::lock_guard lock(mutex_);
    callbacks_ = std::move(callbacks);
}

void VideoReceiver::publishStatus(const VideoStreamStatus& status, bool newFrame) {
    VideoCallbacks callbacks;
    bool stateChanged;
    {
        std::lock_guard lock(mutex_);
        stateChanged = status_.state != status.state;
        status_ = status;
        callbacks = callbacks_;
    }
    if (stateChanged && callbacks.statusChanged) callbacks.statusChanged(status);
    if (newFrame && callbacks.frameAvailable) callbacks.frameAvailable(status.streamId);
}

void VideoReceiver::decodeFile(std::string path) {
    VideoStreamStatus current;
    current.streamId.value = "main";
    current.state = VideoPlaybackState::Receiving;
    publishStatus(current);
    FfmpegVideoDecoder decoder;
    FilePlaybackClock clock;
    VideoStatusMonitor monitor;
    MonotonicTimePoint deadline;
    MonotonicTimePoint lastPublished;
    bool skipped = false;
    const auto waitUntil = [&](MonotonicTimePoint target) {
        std::unique_lock lock(mutex_);
        return playbackWake_.wait_until(lock, target, [this] { return stopRequested_.load(); });
    };
    const auto shouldConvert = [&](const VideoFrameTiming& timing) {
        deadline = clock.schedule(timing);
        monitor.recordDecode(timing, current);
        const auto now = std::chrono::steady_clock::now();
        // 超过一帧时跳过 RGBA 转换，持续过载时仍至少每 100 ms 尝试更新。
        skipped = now > deadline + clock.duration()
            && now - lastPublished < std::chrono::milliseconds(100);
        if (skipped) ++current.discardedFrames;
        return !skipped;
    };
    const auto publishFrame = [&](SharedVideoFrame frame) {
        if (waitUntil(deadline)) return;
        if (skipped) --current.discardedFrames; // EOF 补回的最后一帧
        lastPublished = std::chrono::steady_clock::now();
        current.state = VideoPlaybackState::Playing;
        current.lastDecodedAt = frame->timing.decodedAt;
        frameBuffer_.publish(std::move(frame));
        publishStatus(current, true);
    };
    const bool success = !stopRequested_ && decoder.openFile(path)
        && !stopRequested_ && decoder.readVideoStreamInfo() && decoder.initializeDecoder()
        && decoder.decodeFile(publishFrame, &stopRequested_, shouldConvert);
    if (success) waitUntil(deadline + clock.duration());
    if (stopRequested_) return;
    current.state = success ? VideoPlaybackState::Unavailable : VideoPlaybackState::Fault;
    if (!success) {
        current.lastError = Error{OperationErrorCode::InvalidPayload,
            decoder.lastError().empty() ? "Cannot open or decode video" : decoder.lastError()};
    }
    publishStatus(current);
}
}
