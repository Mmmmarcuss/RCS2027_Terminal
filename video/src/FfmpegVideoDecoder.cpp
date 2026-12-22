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

#if defined(TERMINAL_HAS_FFMPEG) && defined(_WIN32)
#define NOMINMAX
#include <d3d11.h>
#include <wrl/client.h>
#endif
#ifdef TERMINAL_HAS_FFMPEG
extern "C" //表示这些函数采用c语言的链接方式。
{
#include <libavformat/avformat.h>
#ifdef _WIN32
#include <libavutil/hwcontext_d3d11va.h>
#endif
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <libavcodec/avcodec.h> //FFmpeg 提供的视频及音频编解码相关头文件
}
#endif

namespace terminal::video {
#if defined(TERMINAL_HAS_FFMPEG) && defined(_WIN32)
using Microsoft::WRL::ComPtr;

// GPU 视频处理器复用转换状态，输出纹理由每个显示帧独立持有。
struct FfmpegVideoDecoder::TextureConverter {
    ComPtr<ID3D11VideoDevice> videoDevice;
    ComPtr<ID3D11VideoContext> context;
    ComPtr<ID3D11VideoProcessorEnumerator> formats;
    ComPtr<ID3D11VideoProcessor> processor;
    UINT width = 0, height = 0;

    bool initialize(ID3D11Device* device, UINT w, UINT h) {
        ComPtr<ID3D11DeviceContext> immediate;
        device->GetImmediateContext(&immediate);
        if (FAILED(device->QueryInterface(IID_PPV_ARGS(videoDevice.ReleaseAndGetAddressOf())))
            || FAILED(immediate.As(&context))) return false;
        D3D11_VIDEO_PROCESSOR_CONTENT_DESC desc{};
        desc.InputFrameFormat = D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE;
        desc.InputFrameRate = desc.OutputFrameRate = {60, 1};
        desc.InputWidth = desc.OutputWidth = w;
        desc.InputHeight = desc.OutputHeight = h;
        desc.Usage = D3D11_VIDEO_USAGE_PLAYBACK_NORMAL;
        if (FAILED(videoDevice->CreateVideoProcessorEnumerator(&desc, formats.ReleaseAndGetAddressOf()))
            || FAILED(videoDevice->CreateVideoProcessor(formats.Get(), 0, processor.ReleaseAndGetAddressOf()))) return false;
        width = w;
        height = h;
        return true;
    }

    bool convert(const AVFrame* frame, VideoFrame& output) {
        auto* input = reinterpret_cast<ID3D11Texture2D*>(frame->data[0]);
        ComPtr<ID3D11Device> device;
        input->GetDevice(&device);
        if ((width != output.widthPixels || height != output.heightPixels)
            && !initialize(device.Get(), output.widthPixels, output.heightPixels)) return false;

        D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC source{};
        source.ViewDimension = D3D11_VPIV_DIMENSION_TEXTURE2D;
        source.Texture2D.ArraySlice = static_cast<UINT>(reinterpret_cast<uintptr_t>(frame->data[1]));
        ComPtr<ID3D11VideoProcessorInputView> in;
        if (FAILED(videoDevice->CreateVideoProcessorInputView(input, formats.Get(), &source, &in))) return false;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> texture;
        D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC target{};
        target.ViewDimension = D3D11_VPOV_DIMENSION_TEXTURE2D;
        ComPtr<ID3D11VideoProcessorOutputView> out;
        if (FAILED(device->CreateTexture2D(&desc, nullptr, &texture))
            || FAILED(videoDevice->CreateVideoProcessorOutputView(texture.Get(), formats.Get(), &target, &out))) return false;
        RECT area{0, 0, LONG(width), LONG(height)};
        context->VideoProcessorSetStreamSourceRect(processor.Get(), 0, TRUE, &area);
        context->VideoProcessorSetStreamFrameFormat(processor.Get(), 0, D3D11_VIDEO_FRAME_FORMAT_PROGRESSIVE);
        D3D11_VIDEO_PROCESSOR_COLOR_SPACE space{};
        space.YCbCr_Matrix = frame->colorspace == AVCOL_SPC_BT709
            || (frame->colorspace == AVCOL_SPC_UNSPECIFIED && height >= 720);
        space.Nominal_Range = frame->color_range == AVCOL_RANGE_JPEG ? 2 : 1;
        context->VideoProcessorSetStreamColorSpace(processor.Get(), 0, &space);
        D3D11_VIDEO_PROCESSOR_STREAM stream{};
        stream.Enable = TRUE;
        stream.pInputSurface = in.Get();
        if (FAILED(context->VideoProcessorBlt(processor.Get(), out.Get(), 0, 1, &stream))) return false;
        output.rgbaTexture.reset(texture.Detach(), [](ID3D11Texture2D* t) { t->Release(); });
        output.pixelFormat = PixelFormat::Rgba8888;
        return true;
    }
};
#endif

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
    textureConverter_.reset();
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

bool FfmpegVideoDecoder::initializeDecoder(ID3D11Device* device)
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
    // HEVC 使用帧内并行，避免帧级线程排队，并为界面和通信保留 CPU 资源。
    const char* sliceThreads = std::getenv("RCS_HEVC_SLICE_THREADS");
    if (result >= 0 && parameters->codec_id == AV_CODEC_ID_HEVC
        && sliceThreads && std::string_view(sliceThreads) == "1") {
        const unsigned cores = std::thread::hardware_concurrency();
        decoderContext_->thread_count = cores > 1 ? std::min(cores - 1, 6u) : 1;
        decoderContext_->thread_type = FF_THREAD_SLICE;
    }
#ifdef _WIN32
    if (device && result >= 0) {
        decoderContext_->hw_device_ctx = av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_D3D11VA);
        if (!decoderContext_->hw_device_ctx) return reportError("D3D11VA device allocation", 0);
        auto* hw = reinterpret_cast<AVHWDeviceContext*>(decoderContext_->hw_device_ctx->data);
        device->AddRef();
        static_cast<AVD3D11VADeviceContext*>(hw->hwctx)->device = device;
        result = av_hwdevice_ctx_init(decoderContext_->hw_device_ctx);
        decoderContext_->get_format = [](AVCodecContext*, const AVPixelFormat* choices) {
            for (; *choices != AV_PIX_FMT_NONE; ++choices)
                if (*choices == AV_PIX_FMT_D3D11) return *choices;
            return AV_PIX_FMT_NONE;
        };
        textureConverter_ = std::make_shared<TextureConverter>();
    }
#endif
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
    auto videoFrame = std::make_shared<VideoFrame>();
    videoFrame->streamId.value = "main";
    videoFrame->frameNumber = static_cast<std::uint64_t>(decodedFrameCount_);
    videoFrame->widthPixels = sourceFrame->width;
    videoFrame->heightPixels = sourceFrame->height;
    videoFrame->timing = timing;
#ifdef _WIN32
    if (textureConverter_) {
        if (sourceFrame->format != AV_PIX_FMT_D3D11 || !textureConverter_->convert(sourceFrame, *videoFrame))
            return reportError("D3D11VA GPU texture conversion failed", 0);
    } else
#endif
    {
        auto pixels = std::make_shared<std::vector<std::uint8_t>>();
        if (!convertFrameToRgba(sourceFrame, *pixels)) return {};

        VideoPlane plane;
        plane.byteCount = pixels->size();
        plane.strideBytes = static_cast<std::size_t>(sourceFrame->width) * 4;
        plane.pixelStorage = std::move(pixels);

        videoFrame->pixelFormat = PixelFormat::Rgba8888;
        videoFrame->planes.push_back(std::move(plane));
    }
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
                return reportError("avcodec_send_packet", sent);
            accepted = sent == 0;
        }

        const int result = avcodec_receive_frame(decoderContext_, frame);
        session.decodeTime += std::chrono::steady_clock::now() - started;
        if (result == AVERROR_EOF && !packet && accepted) return true;
        if (result == AVERROR(EAGAIN) && accepted && packet) return true;
        if (result < 0) return reportError("avcodec_receive_frame", result);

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
