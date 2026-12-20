// 用途：选择运行配置并启动 Qt 应用。
// 开发说明：--smoke-test 只检查离线窗口，客户端不自动启动模拟器。
#include "AppBootstrap.h"
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QDebug>

int main(int argc, char** argv) {
    QGuiApplication qtApplication(argc, argv);
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"simulate", "Use the bundled loopback MQTT profile."});
    parser.addOption({"config", "Use a simulation or competition profile.", "path"});
    parser.addOption({"smoke-test", "Open the offline window briefly."});
    parser.process(qtApplication);
    if (parser.isSet("simulate") + parser.isSet("config") + parser.isSet("smoke-test") > 1
        || (parser.isSet("config") && parser.value("config").isEmpty())) {
        qCritical() << "Select one mode only, with a nonempty config path.";
        return 2;
    }
    const auto config = terminal::app::AppConfigLoader::load(parser.isSet("simulate")
        ? QStringLiteral(":/config/run_profiles/simulation.example.json") : parser.value("config"));
    if (!config.ok()) {
        qCritical() << config.error().message.c_str();
        return 2;
    }
    terminal::app::AppBootstrap appBootstrap;
    if (!appBootstrap.start(config.value())) return 1;
    if (parser.isSet("smoke-test"))
        QTimer::singleShot(300, &qtApplication, &QCoreApplication::quit);
    return qtApplication.exec();
}
