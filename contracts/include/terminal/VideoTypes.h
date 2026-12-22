/**
 * 文件用途：规定已经解码的一张视频画面，以及视频是否正常的数据格式。
 * 举个例子：VideoFrame记录画面宽高、像素格式和像素内存；VideoStreamStatus记录收包、解码、显示等阶段的情况。
 * 谁来使用：视频处理模块提供画面，显示模块按约定读取，多处显示可以共用同一份只读画面。
 * 开发时注意：它不是UDP分片格式，也不会解码；发布后不能改像素内存，hasValidRange只检查内存范围。
 */
#pragma once

#include "FieldValidityTypes.h"
#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

struct ID3D11Texture2D;
namespace terminal {
enum class PixelFormat { Unknown, Rgba8888, Bgra8888, Nv12, Yuv420p };
struct VideoPlane {
    std::shared_ptr<const std::vector<std::uint8_t>> pixelStorage;
    std::size_t byteOffset = 0;
    std::size_t byteCount = 0;
    std::size_t strideBytes = 0;
    bool hasValidRange() const noexcept {
        return pixelStorage && byteOffset <= pixelStorage->size() && byteCount <= pixelStorage->size() - byteOffset;
    }
};
struct VideoFrameTiming {
    std::string clockDomainId;
    std::optional<MonotonicTimePoint> firstPacketAt, assembledAt, decodedAt, presentedAt;
    // 媒体时间与本机单调时钟分开，裸流允许没有 PTS。
    std::optional<std::chrono::microseconds> presentationTime;
    std::chrono::microseconds frameDuration{};
    std::chrono::nanoseconds decodeTime{};
};
struct VideoFrame {
    VideoStreamId streamId;
    SessionGeneration sessionGeneration = 0;
    std::uint64_t frameNumber = 0;
    std::uint32_t widthPixels = 0, heightPixels = 0;
    PixelFormat pixelFormat = PixelFormat::Unknown;
    std::vector<VideoPlane> planes;
    VideoFrameTiming timing;
    std::shared_ptr<ID3D11Texture2D> rgbaTexture;
};
using SharedVideoFrame = std::shared_ptr<const VideoFrame>;
enum class VideoPlaybackState { Unavailable, Receiving, Playing, Stalled, Fault };
struct VideoStreamStatus {
    VideoStreamId streamId;
    SessionGeneration sessionGeneration = 0;
    VideoPlaybackState state = VideoPlaybackState::Unavailable;
    std::optional<MonotonicTimePoint> lastPacketAt, lastAssembledAt, lastDecodedAt, lastPresentedAt;
    std::uint64_t droppedPackets = 0, discardedFrames = 0;
    double decodedFramesPerSecond = 0;
    std::optional<Error> lastError;
    double averageDecodeMs = 0;
};
}
