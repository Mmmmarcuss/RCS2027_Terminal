// 用途：离屏验证真实窗口的像素、播放结束、错误提示与播放中退出。
// 开发说明：默认生成红色短片，额外传入长视频时改为验证连续刷新后提前退出。
#include "AppBootstrap.h"
#include <QGuiApplication>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QProcess>
#include <QFile>
#include <QThread>

static bool checkWindow(const QString& path, const QString& expected, bool full = false) {
    terminal::app::AppBootstrap app;
    if (!app.start({}, path)) return false;
    auto* window = qobject_cast<QQuickWindow*>(QGuiApplication::topLevelWindows().value(0));
    if (!window) return false;
    auto* label = window->findChild<QObject*>("videoStatusLabel");
    auto* statistics = window->findChild<QObject*>("videoStatistics");
    if (!label || !statistics) return false;
    QString firstStatus;
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < (full ? 90000 : 8000)) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(10);
        const auto text = label->property("text").toString();
        if (!text.startsWith(expected)) continue;
        if (expected == QStringLiteral("播放失败")) return true;
        const auto image = window->grabWindow();
        if (image.isNull()) continue;
        const auto center = image.pixelColor(image.width()/2, image.height()/2);
        if (expected == QStringLiteral("播放结束")) {
            const auto metrics = statistics->property("text").toString();
            qInfo() << timer.elapsed() << text << metrics;
            if (full) return text.contains(QStringLiteral("第 1800 帧")) && timer.elapsed() >= 29800;
            if (timer.elapsed() < 380 || metrics.contains(QStringLiteral("解码 0.0 FPS"))) return false;
            if (text.contains(QStringLiteral("第 12 帧")) && center.red() > 220
                && center.green() < 30 && center.blue() < 30) return true;
        } else if (firstStatus.isEmpty()) {
            firstStatus = text;
        } else if (firstStatus != text) {
            qInfo() << firstStatus << text;
            return true;
        }
    }
    qWarning() << "Unexpected video output" << label->property("text");
    return false;
}

// 人为阻塞首帧回调，让后续帧过期。检查跳帧后仍能到达末帧。
static bool checkLateFrames(const QString& path) {
    terminal::video::VideoReceiver receiver;
    receiver.setCallbacks({[&](const terminal::VideoStreamId& id) {
        if (receiver.latestFrame(id)->frameNumber == 1) QThread::msleep(180);
    }, {}});
    receiver.startFile(path.toStdString());
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 4000) {
        const auto status = receiver.status({"main"});
        if (status.state == terminal::VideoPlaybackState::Unavailable && status.lastDecodedAt) {
            const auto frame = receiver.latestFrame({"main"});
            return frame && frame->frameNumber == 12 && status.discardedFrames > 0
                && frame->timing.presentationTime.has_value();
        }
        QThread::msleep(10);
    }
    return false;
}

int main(int argc, char** argv) {
    QGuiApplication application(argc, argv);
    const auto args = application.arguments();
    if (args.size() == 4) return checkWindow(args.at(2), QStringLiteral("播放结束"), true) ? 0 : 1;
    if (args.size() == 3) return checkWindow(args.at(2), QStringLiteral("播放中")) ? 0 : 1;
    QTemporaryDir directory;
    if (!directory.isValid() || args.size() != 2) return 2;
    const auto path = directory.filePath("red.mp4");
    if (QProcess::execute(args.at(1), {"-loglevel", "error", "-f", "lavfi", "-i",
        "color=c=red:s=320x180:r=30", "-frames:v", "12", "-c:v", qgetenv("RCS_VIDEO_DECODER") == "hardware" ? "libx265" : "mpeg4", path}) != 0) return 3;
    if (!checkWindow(path, QStringLiteral("播放结束"))) return 4;
    if (!checkLateFrames(path)) return 7;
    QFile invalid(directory.filePath("invalid.mp4"));
    if (!invalid.open(QIODevice::WriteOnly)) return 5;
    invalid.write("invalid");
    invalid.close();
    return checkWindow(invalid.fileName(), QStringLiteral("播放失败")) ? 0 : 6;
}
