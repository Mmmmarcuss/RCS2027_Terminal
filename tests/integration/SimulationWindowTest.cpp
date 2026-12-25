// 用途：启动临时本机 Broker 和独立模拟器，检查真实 QML 标签。
// 开发说明：只操作本测试创建的进程。自动选择临时端口，不占用开发配置的端口。
#include "AppBootstrap.h"
#include <QGuiApplication>
#include <QProcess>
#include <QTcpServer>
#include <QTcpSocket>
#include <QWindow>
#include <QElapsedTimer>
#include <QDebug>
#include <QThread>

namespace {
template<class Condition>
bool waitUntil(Condition condition, int timeoutMs = 5000) {
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(10);
    }
    return condition();
}

class TestProcess : public QProcess {
public:
    ~TestProcess() override { stop(); }
    void stop() {
        if (state() != QProcess::NotRunning) {
            kill();
            waitForFinished(3000);
        }
    }
};
}

int main(int argc, char** argv) {
    QGuiApplication qtApplication(argc, argv);
    const auto args = qtApplication.arguments();
    if (args.size() != 3) return 1;
    // 同一轮 QML 读取跨过 500 ms 的过期时刻时，字段要等刷新通知才消失。
    {
        terminal::app::MessagePanel panel;
        panel.boundId = 3;
        panel.updateLink({terminal::ConnectionState::Connected, 1});
        terminal::DecodedMessageContents sample;
        sample.messageName = "RobotDynamicStatus";
        sample.fieldsJson = R"({"current_health":90})";
        panel.receive(sample);
        if (!waitUntil([&] { return panel.status().contains("RobotDynamicStatus"); })) return 54;
        const auto status = panel.status();
        const auto health = panel.teamHealth();
        QThread::msleep(550);
        if (panel.status() != status || panel.teamHealth() != health) return 55;
        if (!waitUntil([&] { return !panel.status().contains("RobotDynamicStatus"); })
            || panel.teamHealth() == health) return 56;
    }
    QTcpServer portProbe;
    if (!portProbe.listen(QHostAddress::LocalHost, 0)) return 2;
    const auto port = portProbe.serverPort();
    portProbe.close();
    const auto portText = QString::number(port);
    TestProcess broker;
    TestProcess simulator;
    auto startBroker = [&] {
        broker.start(args[1], {"-p", portText});
        if (!broker.waitForStarted()) return false;
        return waitUntil([&] {
            QTcpSocket probe;
            probe.connectToHost(QHostAddress::LocalHost, port);
            return probe.waitForConnected(100) && broker.state() == QProcess::Running;
        });
    };
    // 先让客户端遇到连接拒绝，再启动 Broker，验证首次失败也能恢复。

    auto loaded = terminal::app::AppConfigLoader::load(":/config/run_profiles/simulation.example.json");
    if (!loaded.ok()) return 4;
    auto config = loaded.value();
    config.mqttEndpoint.port = port;
    config.robotFieldTimeout = terminal::Milliseconds(1600);
    terminal::app::AppBootstrap appBootstrap;
    if (!appBootstrap.start(config)) return 5;
    auto* window = qtApplication.topLevelWindows().value(0);
    if (!window) return 6;
    auto* health = window->findChild<QObject*>("healthLabel");
    auto* freshness = window->findChild<QObject*>("freshnessLabel");
    auto* link = window->findChild<QObject*>("connectionLabel");
    if (!health || !freshness || !link) return 7;
    auto expect = [&](const QString& value, const QString& status, int timeoutMs = 5000) {
        const bool matched = waitUntil([&] {
            return health->property("text").toString() == value && freshness->property("text").toString() == status;
        }, timeoutMs);
        qInfo() << link->property("text") << health->property("text") << freshness->property("text");
        return matched;
    };
    auto connected = [&] { return link->property("text").toString().endsWith(QStringLiteral("已连接")); };
    if (!expect("--", QStringLiteral("未收到"))) return 8;
    if (!waitUntil([&] { return link->property("text").toString().contains(QStringLiteral("等待重试")); }))
        return 15;
    if (!startBroker() || !waitUntil(connected, 8000)) return 3;
    simulator.start(args[2], {portText});
    if (!expect("90", QStringLiteral("有效"))) return 9;
    auto labelText = [&](const QString& name) {
        const auto* item = window->findChild<QObject*>(name);
        return item ? item->property("text").toString() : QString{};
    };
    if (!waitUntil([&] {
        auto text=labelText("matchBar");
        return text.contains("07:00") && text.contains(QStringLiteral("暂停"))
            && text.contains(QStringLiteral("准备")) && !text.contains(QStringLiteral("平局"));
    })) return 52;
    if (window->findChild<QObject*>("reservedLabel")) return 16;
    if (labelText("currentHeatLabel") != QStringLiteral("12.5") ||
        labelText("currentHeatStatus") != QStringLiteral("有效")) return 21;
    if (labelText("lastProjectileFireRateLabel") != QStringLiteral("18.25") ||
        labelText("lastProjectileFireRateStatus") != QStringLiteral("有效")) return 22;
    if (labelText("currentBufferEnergyLabel") != QStringLiteral("50") ||
        labelText("currentBufferEnergyStatus") != QStringLiteral("有效")) return 24;
    if (labelText("currentExperienceLabel") != QStringLiteral("120") ||
        labelText("currentExperienceStatus") != QStringLiteral("有效")) return 25;
    if (labelText("experienceForUpgradeLabel") != QStringLiteral("80") ||
        labelText("experienceForUpgradeStatus") != QStringLiteral("有效")) return 26;
    if (labelText("totalProjectilesFiredLabel") != QStringLiteral("25") ||
        labelText("totalProjectilesFiredStatus") != QStringLiteral("有效")) return 27;
    if (labelText("remainingAmmoLabel") != QStringLiteral("75") ||
        labelText("remainingAmmoStatus") != QStringLiteral("有效")) return 28;
    if (labelText("isOutOfCombatLabel") != QStringLiteral("是") ||
        labelText("isOutOfCombatStatus") != QStringLiteral("有效")) return 29;
    if (labelText("outOfCombatCountdownLabel") != QStringLiteral("0") ||
        labelText("outOfCombatCountdownStatus") != QStringLiteral("有效")) return 30;
    if (labelText("canRemoteHealLabel") != QStringLiteral("否") ||
        labelText("canRemoteHealStatus") != QStringLiteral("有效")) return 31;
    if (labelText("canRemoteAmmoLabel") != QStringLiteral("是") ||
        labelText("canRemoteAmmoStatus") != QStringLiteral("有效")) return 32;
    if (!waitUntil([&] {
        return labelText("currentHeatStatus") == QStringLiteral("已过期")
            && labelText("currentHeatLabel") == "12.5" && labelText("freshnessLabel") == QStringLiteral("有效");
    })) return 34;
    if (!expect("0", QStringLiteral("有效"), 6500)) return 35;
    if (labelText("currentHeatStatus") != QStringLiteral("有效") || labelText("currentHeatLabel") != "16.5"
        || labelText("canRemoteAmmoLabel") != QStringLiteral("否")) return 36;
    auto& panel = appBootstrap.messagePanel();
    if (panel.incoming().size() != 23 || panel.outgoing().size() != 9) return 40;
    for (const auto& name : panel.incoming()) {
        const auto text = panel.latest(name);
        if (!text.contains("\":")) {
            qWarning() << "Missing fields" << name << text;
            return 41;
        }
    }
    if (panel.send("CommonCommand", R"({"cmd_type":1,"param":9})")
        || panel.send("CustomControl", R"({"data":[256]})")
        || panel.send("GameStatus", "{}")) return 42;
    for (const auto& name : panel.outgoing()) {
        if (!panel.send(name, panel.sample(name))) {
            qWarning() << name << panel.delivery();
            return 43;
        }
        // 紧接首次发送检查限频，不把其余命令和 Broker 响应耗时计入 500 ms。
        if (name=="MapClickCmd" && panel.send(name, panel.sample(name))) return 44;
    }
    if (!waitUntil([&] { return panel.delivery().contains("Broker"); }, 1000)) return 47;
    QByteArray log;
    if (!waitUntil([&] {
        log += simulator.readAllStandardError();
        for (const auto& name : panel.outgoing())
            if (!log.contains("received " + name.toUtf8() + " {")) return false;
        return true;
    }, 2000)) {
        qWarning() << log << panel.delivery();
        return 45;
    }
    QThread::msleep(20);
    if (panel.startStream("CommonCommand", panel.sample("CommonCommand"))) return 48;
    if (!panel.startStream("CustomControl", panel.sample("CustomControl"))) return 49;
    if (!waitUntil([&] {
        log += simulator.readAllStandardError();
        return log.count("received CustomControl ") >= 4;
    }, 1000)) return 50;
    panel.stopStream();
    simulator.stop();
    if (!expect("0", QStringLiteral("已过期")) || !connected()) return 10;
    broker.stop();
    if (!waitUntil([&] { return !connected(); })) return 11;
    if (!labelText("matchBar").contains(QStringLiteral("失效"))) return 53;
    if (panel.send("CommonCommand", panel.sample("CommonCommand"))) return 46;
    if (!startBroker() || !waitUntil(connected, 8000)) return 12;
    if (!expect("0", QStringLiteral("已失效"))) return 13;
    simulator.start(args[2], {portText});
    if (!expect("90", QStringLiteral("有效"))) return 14;
    bool verified=false;
    for (const auto& [topic,stats]:appBootstrap.topicStatistics()) {
        if (topic.find("RobotDynamicStatus")==std::string::npos) continue;
        verified=stats.appliedCount>=2 && stats.decodedCount>=stats.appliedCount
            && stats.lastAppliedAt && stats.lastReceivedAt && stats.receivedCount>=stats.decodedCount;
    }
    if (!verified) return 51;
}
