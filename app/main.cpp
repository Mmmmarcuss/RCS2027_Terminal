// 用途：选择运行配置并启动 Qt 应用。
// 开发说明：--smoke-test 只检查离线窗口，客户端不自动启动模拟器。
#include "AppBootstrap.h"
#include "terminal/video/FfmpegVideoDecoder.h"
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QDebug>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QCryptographicHash>

int main(int argc, char** argv) {
    QGuiApplication qtApplication(argc, argv);

    const bool hevcAvailable =
        terminal::video::FfmpegVideoDecoder::isHevcDecoderAvailable();
    qDebug() << "HEVC decoder available:" << hevcAvailable;

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"simulate", "Use the bundled loopback MQTT profile."});
    parser.addOption({"config", "Use a simulation or competition profile.", "path"});
    parser.addOption({"smoke-test", "Open the offline window briefly."});
    parser.addOption({"check-video", "Decode a local video file and print statistics.", "path"});
    parser.addOption({"play-video", "Display a local video in the operator window.", "path"});
    parser.addOption({"video-udp","Listen for HEVC video on UDP 3334."});
    parser.process(qtApplication);
    if (parser.isSet("simulate") + parser.isSet("config") + parser.isSet("smoke-test") + parser.isSet("check-video")
            + parser.isSet("play-video") > 1 || (parser.isSet("video-udp") && (parser.isSet("play-video") || parser.isSet("check-video")))
        || (parser.isSet("config") && parser.value("config").isEmpty())) {
        qCritical() << "Select one mode only, with a nonempty config path.";
        return 2;
    }
    if (parser.isSet("check-video")) {
        terminal::video::FfmpegVideoDecoder decoder;
        const auto videoPath = parser.value("check-video").toStdString();
        const bool opened = decoder.openFile(videoPath);
        qDebug() << "Video opened:" << opened;
        const bool streamInfoRead = opened && decoder.readVideoStreamInfo();
        if (streamInfoRead) {
            qDebug() << "Video stream index:" << decoder.videoStreamIndex();
            qDebug() << "Codec:" << decoder.codecName().c_str();
            qDebug() << "Width:" << decoder.width();
            qDebug() << "Height:" << decoder.height();
            qDebug() << "Raw frame rate:" << decoder.rawFps();
            qDebug() << "Average frame rate:" << decoder.averageFps();
        } else {
            qWarning() << (opened ? "No usable video stream" : "Cannot open input");
        }
        qDebug() << "Video stream info read:" << streamInfoRead;
        const bool initialized = streamInfoRead && decoder.initializeDecoder();
        qDebug() << "Decoder initialized:" << initialized;
        QElapsedTimer timer;
        timer.start();
        const bool decoded = initialized && decoder.decodeFile();
        const double elapsedMs = timer.nsecsElapsed() / 1.0e6;
        const int frames = decoder.decodedFrameCount();
        qDebug() << "Decode successful:" << decoded;
        qDebug() << "Decoded frames:" << frames;
        qDebug() << "Decode errors:" << decoder.decodeErrorCount();
        if (initialized) {
            qDebug() << "Read and decode (ms):" << elapsedMs;
            if (frames > 0 && elapsedMs > 0) {
                qDebug() << "Average ms/frame:" << elapsedMs / frames;
                qDebug() << "Decode FPS:" << frames * 1000.0 / elapsedMs;
            }
        }
        if (!decoder.lastError().empty()) qWarning() << decoder.lastError().c_str();
        // 先关闭输入，再读取外部持有的帧，验证像素生命周期。
        const auto frame = decoder.latestFrame();
        decoder.closeFile();
        if (!decoded || decoder.latestFrame() || !frame || frame->planes.size() != 1)
            return 1;

        const auto& plane = frame->planes.front();
        const bool valid = frame->pixelFormat == terminal::PixelFormat::Rgba8888
            && frame->frameNumber == static_cast<std::uint64_t>(frames)
            && frame->timing.decodedAt.has_value() && frame->widthPixels && frame->heightPixels
            && plane.hasValidRange() && plane.strideBytes == std::size_t(frame->widthPixels) * 4
            && plane.byteCount == plane.strideBytes * frame->heightPixels;
        qDebug() << "Last frame after close:" << frame->frameNumber
                 << frame->widthPixels << "x" << frame->heightPixels;
        qDebug() << "RGBA stride:" << plane.strideBytes << "bytes:" << plane.byteCount;
        qDebug() << "Valid shared frame:" << valid;
        if (!valid) return 1;

        const QByteArrayView bytes(reinterpret_cast<const char*>(plane.pixelStorage->data() + plane.byteOffset),
                                   qsizetype(plane.byteCount));
        qDebug().noquote() << "Last RGBA SHA256:"
                           << QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
        return 0;
    }

    const auto config = terminal::app::AppConfigLoader::load(parser.isSet("simulate")
        ? QStringLiteral(":/config/run_profiles/simulation.example.json") : parser.value("config"));
    if (!config.ok()) {
        qCritical() << config.error().message.c_str();
        return 2;
    }
    terminal::app::AppBootstrap appBootstrap;
    QString videoPath = parser.isSet("video-udp") ? QStringLiteral("udp:3334") : QString{};
    if (parser.isSet("play-video")) {
        const QFileInfo file(parser.value("play-video"));
        if (!file.isFile() || !file.isReadable()) {
            qCritical() << "Cannot read local video:" << file.filePath();
            return 2;
        }
        videoPath = file.absoluteFilePath();
    }
    if (!appBootstrap.start(config.value(), videoPath)) return 1;
    if (parser.isSet("smoke-test"))
        QTimer::singleShot(300, &qtApplication, &QCoreApplication::quit);
    return qtApplication.exec();
}
