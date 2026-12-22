// 用途：检查 HEVC 支持，读取视频流并逐帧解码本地文件。
// 开发说明：重新打开前先释放旧输入，允许重复关闭。
#include "terminal/video/FfmpegVideoDecoder.h"
#include <algorithm>
#include <cstdlib>
#include <string_view>
#include <memory>
#include <thread>
#include <chrono>
#include <utility>

#ifdef TERMINAL_HAS_FFMPEG
extern "C" //表示这些函数采用c语言的链接方式。
{
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <libavutil/hwcontext.h>
#include <libavcodec/avcodec.h> //FFmpeg 提供的视频及音频编解码相关头文件
}
#endif

namespace terminal::video {

bool FfmpegVideoDecoder::isHevcDecoderAvailable() //static成员，实现时不需要再次写static
{
#ifdef TERMINAL_HAS_FFMPEG
    const AVCodec* decoder =
        avcodec_find_decoder(AV_CODEC_ID_HEVC);
    return decoder!=nullptr;
#else
    return false;
#endif
}

void FfmpegVideoDecoder::resetStreamInfo()
{
#ifdef TERMINAL_HAS_FFMPEG
    sws_freeContext(colorConverter_);
    colorConverter_ = nullptr;
    avcodec_free_context(&decoderContext_);
#endif
    latestFrame_.reset();
    decodedFrameCount_ = decodeErrorCount_ = 0;
    lastError_.clear();
    videoStreamIndex_ = -1;
    codecName_.clear();
    width_ = height_ = 0;
    rawFps_ = averageFps_ = 0;
}

bool FfmpegVideoDecoder::readVideoStreamInfo()
{
    resetStreamInfo();
#ifdef TERMINAL_HAS_FFMPEG
    if (!formatContext_ || avformat_find_stream_info(formatContext_, nullptr) < 0)
        return false;

    const int streamIndex = av_find_best_stream(
        formatContext_, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
    if (streamIndex < 0) return false;

    const AVStream* videoStream = formatContext_->streams[streamIndex];
    const AVCodecParameters* codecParameters = videoStream->codecpar;
    if (!codecParameters || codecParameters->codec_id == AV_CODEC_ID_NONE
        || codecParameters->width <= 0 || codecParameters->height <= 0)
        return false;

    videoStreamIndex_ = streamIndex;
    codecName_ = avcodec_get_name(codecParameters->codec_id);
    width_ = codecParameters->width;
    height_ = codecParameters->height;

    // 裸流的两种帧率估计可能不同，0 表示未知。
    const auto toFps = [](AVRational rate) {
        return rate.num > 0 && rate.den > 0 ? av_q2d(rate) : 0.0;
    };
    rawFps_ = toFps(videoStream->r_frame_rate);
    averageFps_ = toFps(videoStream->avg_frame_rate);
    return true;
#else
    return false;
#endif
}

bool FfmpegVideoDecoder::reportError(const char* operation, int code)
{
    lastError_ = operation;
#ifdef TERMINAL_HAS_FFMPEG
    char detail[AV_ERROR_MAX_STRING_SIZE]{};
    if (code < 0 && av_strerror(code, detail, sizeof(detail)) == 0)
        lastError_ += std::string(": ") + detail;
#endif
    return false;
}

bool FfmpegVideoDecoder::initializeDecoder()
{
#ifdef TERMINAL_HAS_FFMPEG
    lastError_.clear();
    avcodec_free_context(&decoderContext_);
    if (!formatContext_ || videoStreamIndex_ < 0)
        return reportError("Missing video stream", 0);

    const auto* parameters = formatContext_->streams[videoStreamIndex_]->codecpar;
    const AVCodec* decoder = avcodec_find_decoder(parameters->codec_id);
    if (!decoder) return reportError("Decoder unavailable", AVERROR_DECODER_NOT_FOUND);
    decoderContext_ = avcodec_alloc_context3(decoder);
    if (!decoderContext_) return reportError("avcodec_alloc_context3", AVERROR(ENOMEM));

    int result = avcodec_parameters_to_context(decoderContext_, parameters);
    // 仅显式请求时启用 D3D11VA。设备引用由解码上下文释放。
    const char* mode = std::getenv("RCS_VIDEO_DECODER");
    if (result >= 0 && mode && std::string_view(mode) == "hardware") {
        bool supported = false;
        for (int i = 0; const auto* config = avcodec_get_hw_config(decoder, i); ++i) {
            if (config->device_type == AV_HWDEVICE_TYPE_D3D11VA
                && config->pix_fmt == AV_PIX_FMT_D3D11
                && (config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX)) {
                supported = true;
                break;
            }
        }
        if (!supported) {
            avcodec_free_context(&decoderContext_);
            return reportError("Decoder does not support D3D11VA", 0);
        }
        result = av_hwdevice_ctx_create(&decoderContext_->hw_device_ctx,
                                        AV_HWDEVICE_TYPE_D3D11VA, nullptr, nullptr, 0);
        if (result < 0) {
            avcodec_free_context(&decoderContext_);
            return reportError("Create D3D11VA device", result);
        }
        decoderContext_->get_format = [](AVCodecContext*, const AVPixelFormat* formats) {
            for (; *formats != AV_PIX_FMT_NONE; ++formats)
                if (*formats == AV_PIX_FMT_D3D11) return *formats;
            return AV_PIX_FMT_NONE;
        };
    }
    // HEVC 使用帧内并行，避免帧级线程排队，并为界面和通信保留 CPU 资源。
    const char* sliceThreads = std::getenv("RCS_HEVC_SLICE_THREADS");
    if (result >= 0 && !decoderContext_->hw_device_ctx && parameters->codec_id == AV_CODEC_ID_HEVC
        && sliceThreads && std::string_view(sliceThreads) == "1") {
        const unsigned cores = std::thread::hardware_concurrency();
        decoderContext_->thread_count = cores > 1 ? std::min(cores - 1, 6u) : 1;
        decoderContext_->thread_type = FF_THREAD_SLICE;
    }
    if (result >= 0) result = avcodec_open2(decoderContext_, decoder, nullptr);
    if (result < 0) {
        avcodec_free_context(&decoderContext_);
        return reportError("Initialize decoder", result);
    }
    return true;
#else
    return reportError("FFmpeg disabled", 0);
#endif
}

#ifdef TERMINAL_HAS_FFMPEG
bool FfmpegVideoDecoder::convertFrameToRgba(
    const AVFrame* sourceFrame, std::vector<std::uint8_t>& rgbaPixels)
{
    if (!sourceFrame || !sourceFrame->data[0] || sourceFrame->format < 0)
        return reportError("Invalid input frame", AVERROR(EINVAL));

    const int width = sourceFrame->width;
    const int height = sourceFrame->height;
    const int bytes = av_image_get_buffer_size(AV_PIX_FMT_RGBA, width, height, 1);
    if (bytes < 0) return reportError("av_image_get_buffer_size", bytes);

    const auto sourceFormat = static_cast<AVPixelFormat>(sourceFrame->format);
    colorConverter_ = sws_getCachedContext(colorConverter_, width, height, sourceFormat,
        width, height, AV_PIX_FMT_RGBA, SWS_BILINEAR, nullptr, nullptr, nullptr);
    if (!colorConverter_) return reportError("sws_getCachedContext", 0);

    // 输出为单平面、紧密排列的 RGBA8888，输入行跨度由解码器提供。
    rgbaPixels.resize(bytes);
    std::uint8_t* destinationData[4] = {rgbaPixels.data()};
    const int destinationLineSize[4] = {width * 4};
    const int rows = sws_scale(colorConverter_, sourceFrame->data, sourceFrame->linesize,
                               0, height, destinationData, destinationLineSize);
    if (rows != height) {
        rgbaPixels.clear();
        return reportError("Incomplete RGBA conversion", rows);
    }
    return true;
}

VideoFrameTiming FfmpegVideoDecoder::frameTiming(const AVFrame* frame) const {
    VideoFrameTiming timing;
    timing.clockDomainId = "local-steady";
    timing.decodedAt = std::chrono::steady_clock::now();
    const auto timeBase = formatContext_->streams[videoStreamIndex_]->time_base;
    const auto toUs = [timeBase](int64_t ticks) {
        return std::chrono::microseconds(av_rescale_q(ticks, timeBase, AVRational{1, 1000000}));
    };
    const auto pts = frame->best_effort_timestamp != AV_NOPTS_VALUE
        ? frame->best_effort_timestamp : frame->pts;
    if (pts != AV_NOPTS_VALUE) timing.presentationTime = toUs(pts);
    if (frame->duration > 0) timing.frameDuration = toUs(frame->duration);
    if (timing.frameDuration.count() <= 0) {
        const double fps = rawFps_ > 0 ? rawFps_ : averageFps_;
        timing.frameDuration = std::chrono::microseconds(
            static_cast<int64_t>(1000000.0 / (fps > 0 ? fps : 30.0) + 0.5));
    }
    return timing;
}

bool FfmpegVideoDecoder::deliverFrame(const AVFrame* sourceFrame, const VideoFrameTiming& timing,
                                      const FrameCallback& onFrame)
{
    // 播放时钟已跳过的帧不回读。保留原帧时间信息，复用软件帧的 RGBA 转换。
    const auto release = [](AVFrame* frame) { av_frame_free(&frame); };
    std::unique_ptr<AVFrame, decltype(release)> readback(nullptr, release);
    if (decoderContext_->hw_device_ctx) {
        if (sourceFrame->format != AV_PIX_FMT_D3D11)
            return reportError("D3D11VA did not output a hardware frame", 0);
        readback.reset(av_frame_alloc());
        if (!readback) return reportError("Allocate D3D11VA readback frame", AVERROR(ENOMEM));
        const int result = av_hwframe_transfer_data(readback.get(), sourceFrame, 0);
        if (result < 0) return reportError("D3D11VA readback", result);
        sourceFrame = readback.get();
    }
    auto pixels = std::make_shared<std::vector<std::uint8_t>>();
    if (!convertFrameToRgba(sourceFrame, *pixels)) return {};

    VideoPlane plane;
    plane.byteCount = pixels->size();
    plane.strideBytes = static_cast<std::size_t>(sourceFrame->width) * 4;
    plane.pixelStorage = std::move(pixels);

    auto videoFrame = std::make_shared<VideoFrame>();
    videoFrame->streamId.value = "main";
    videoFrame->frameNumber = static_cast<std::uint64_t>(decodedFrameCount_);
    videoFrame->widthPixels = sourceFrame->width;
    videoFrame->heightPixels = sourceFrame->height;
    videoFrame->pixelFormat = PixelFormat::Rgba8888;
    videoFrame->timing = timing;
    videoFrame->planes.push_back(std::move(plane));
    latestFrame_ = std::move(videoFrame);
    if (onFrame) onFrame(latestFrame_);
    return true;
}

bool FfmpegVideoDecoder::decodePacket(const AVPacket* packet, AVFrame* frame, DecodeSession& session)
{
    // 发送端返回 EAGAIN 时保留当前包，先读取已有输出再重试。
    bool accepted = false;
    while (true) {
        const auto started = std::chrono::steady_clock::now();
        if (!accepted) {
            const int sent = avcodec_send_packet(decoderContext_, packet);
            if (sent < 0 && sent != AVERROR(EAGAIN))
                return reportError(decoderContext_->hw_device_ctx ? "D3D11VA send packet" : "avcodec_send_packet", sent);
            accepted = sent == 0;
        }

        const int result = avcodec_receive_frame(decoderContext_, frame);
        session.decodeTime += std::chrono::steady_clock::now() - started;
        if (result == AVERROR_EOF && !packet && accepted) return true;
        if (result == AVERROR(EAGAIN) && accepted && packet) return true;
        if (result < 0) return reportError(decoderContext_->hw_device_ctx ? "D3D11VA receive frame" : "avcodec_receive_frame", result);

        // 每张有效帧独立持有像素，替换最新帧不影响外部已取得的引用。
        if (frame->decode_error_flags || (frame->flags & AV_FRAME_FLAG_CORRUPT))
            ++decodeErrorCount_;
        else {
            ++decodedFrameCount_;
            auto timing = frameTiming(frame);
            timing.decodeTime = session.decodeTime;
            session.decodeTime = {};
            // 保留最近一张跳过的原始帧，若紧接 EOF 则补显末帧。
            av_frame_unref(session.skippedFrame);
            if (session.shouldConvert && !session.shouldConvert(timing)) {
                session.skippedTiming = timing;
                av_frame_move_ref(session.skippedFrame, frame);
            } else if (!deliverFrame(frame, timing, session.onFrame)) {
                return false;
            }
        }
        av_frame_unref(frame);
    }
}
#endif

bool FfmpegVideoDecoder::decodeFile(const FrameCallback& onFrame, const std::atomic<bool>* stopRequested,
                                    const FrameFilter& shouldConvert)
{
    latestFrame_.reset();
    decodedFrameCount_ = decodeErrorCount_ = 0;
    lastError_.clear();
#ifdef TERMINAL_HAS_FFMPEG
    if (!formatContext_ || !decoderContext_ || videoStreamIndex_ < 0)
        return reportError("Decoder not ready", 0);

    const auto freePacket = [](AVPacket* p) { av_packet_free(&p); };
    const auto freeFrame = [](AVFrame* f) { av_frame_free(&f); };
    std::unique_ptr<AVPacket, decltype(freePacket)> packet(av_packet_alloc(), freePacket);
    std::unique_ptr<AVFrame, decltype(freeFrame)> frame(av_frame_alloc(), freeFrame);
    std::unique_ptr<AVFrame, decltype(freeFrame)> skipped(av_frame_alloc(), freeFrame);
    DecodeSession session{onFrame, shouldConvert, skipped.get(), {}, {}};
    if (!packet || !frame || !skipped) return reportError("Allocate packet/frame", AVERROR(ENOMEM));

    while (true) {
        if (stopRequested && stopRequested->load()) return false;
        const int result = av_read_frame(formatContext_, packet.get());
        if (result == AVERROR_EOF) break;
        if (result < 0) return reportError("av_read_frame", result);
        if (packet->stream_index == videoStreamIndex_ && !decodePacket(packet.get(), frame.get(), session)) {
            ++decodeErrorCount_;
            return false;
        }
        av_packet_unref(packet.get());
    }

    // 输入结束后发送空包，直到解码器明确报告 EOF。
    if (!decodePacket(nullptr, frame.get(), session)) {
        ++decodeErrorCount_;
        return false;
    }
    if (skipped->data[0] && !deliverFrame(skipped.get(), session.skippedTiming, onFrame)) return false;
    if (decodeErrorCount_) return reportError("Corrupted frames detected", 0);
    if (!decodedFrameCount_) return reportError("No decoded frames", 0);
    return true;
#else
    return reportError("FFmpeg disabled", 0);
#endif
}

void FfmpegVideoDecoder::closeFile()
{
    resetStreamInfo();
#ifdef TERMINAL_HAS_FFMPEG
    if (formatContext_ != nullptr)
        avformat_close_input(&formatContext_);
#endif
}

FfmpegVideoDecoder::~FfmpegVideoDecoder()
{
    closeFile();
}

bool FfmpegVideoDecoder::openFile(const std::string& filePath)
{
    closeFile();
#ifdef TERMINAL_HAS_FFMPEG
    if (filePath.empty()) return false;
    const int result = avformat_open_input(&formatContext_, filePath.c_str(), nullptr, nullptr);
    return result == 0;
#else
    return false;
#endif
}
}
