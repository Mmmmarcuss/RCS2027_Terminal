/**
 * 文件功用：管理视频输入、解码器和本地文件解码统计。
 * 开发说明：对象独占上下文，关闭文件或对象销毁时释放。
 */
#pragma once
#include "terminal/VideoTypes.h"
#include <functional>
#include <atomic>
#include <string>
#include <vector>
#include <cstdint>

struct ID3D11Device;
struct AVFormatContext;
struct AVCodecContext;
struct AVPacket;
struct AVFrame;
struct SwsContext;

namespace terminal::video {
class FfmpegVideoDecoder
{
public:
    FfmpegVideoDecoder() = default;
    ~FfmpegVideoDecoder();
    FfmpegVideoDecoder(const FfmpegVideoDecoder&) = delete;
    FfmpegVideoDecoder& operator=(const FfmpegVideoDecoder&) = delete;

    static bool isHevcDecoderAvailable();
    //普通成员函数需要先创建对象才能调用，静态成员函数可以直接通过类名调用。
    //isHevcDecoderAvailable函数用于检查解码器是否可用。

    bool openFile(const std::string& filePath);
    bool readVideoStreamInfo();
    bool initializeDecoder(ID3D11Device* device = nullptr);
    using FrameCallback = std::function<void(SharedVideoFrame)>;
    using FrameFilter = std::function<bool(const VideoFrameTiming&)>;
    bool decodeFile(const FrameCallback& onFrame = {}, const std::atomic<bool>* stopRequested = nullptr,
                    const FrameFilter& shouldConvert = {});
    void closeFile();

    // 单线程读取最新帧。调用方保存的共享引用在关闭文件后仍有效。
    SharedVideoFrame latestFrame() const { return latestFrame_; }
    int decodedFrameCount() const { return decodedFrameCount_; }
    int decodeErrorCount() const { return decodeErrorCount_; }
    const std::string& lastError() const { return lastError_; }

    int videoStreamIndex() const { return videoStreamIndex_; }
    const std::string& codecName() const { return codecName_; }
    int width() const { return width_; }
    int height() const { return height_; }
    double rawFps() const { return rawFps_; }
    double averageFps() const { return averageFps_; }

private:
    bool convertFrameToRgba(const AVFrame* sourceFrame, std::vector<std::uint8_t>& rgbaPixels);
    struct TextureConverter;
    std::shared_ptr<TextureConverter> textureConverter_;
    SwsContext* colorConverter_ = nullptr;
    VideoFrameTiming frameTiming(const AVFrame* frame) const;
    bool deliverFrame(const AVFrame* frame, const VideoFrameTiming& timing, const FrameCallback& onFrame);
    struct DecodeSession {
        const FrameCallback& onFrame;
        const FrameFilter& shouldConvert;
        AVFrame* skippedFrame;
        VideoFrameTiming skippedTiming;
        std::chrono::nanoseconds decodeTime{};
    };
    SharedVideoFrame latestFrame_;
    void resetStreamInfo();
    bool decodePacket(const AVPacket* packet, AVFrame* frame, DecodeSession& session);
    bool reportError(const char* operation, int code);
    AVCodecContext* decoderContext_ = nullptr;
    int decodedFrameCount_ = 0;
    int decodeErrorCount_ = 0;
    std::string lastError_;
    int videoStreamIndex_ = -1;
    std::string codecName_;
    int width_ = 0;
    int height_ = 0;
    double rawFps_ = 0;
    double averageFps_ = 0;
    AVFormatContext* formatContext_ = nullptr;
};
}
