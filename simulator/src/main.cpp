// 用途：每秒向本机测试 Topic 发送完整或部分 RobotDynamicStatus。
// 开发说明：第一个参数可指定本机端口；关闭本进程即可观察数据过期。
#include "terminal/protocol/MqttTopicRegistry.h"
#include "robomaster2027.qpb.h"
#include <QCoreApplication>
#include <QMqttClient>
#include <QProtobufSerializer>
#include <QTimer>
#include <QDebug>
#include <array>

int main(int argc, char** argv) {
    QCoreApplication qtApplication(argc, argv);
    const auto port = qtApplication.arguments().value(1, "18883").toUShort();
    if (!port || argc > 2) {
        qCritical() << "Usage: RobotStatusSimulator [port]";
        return 2;
    }

    QMqttClient mqttClient;
    mqttClient.setHostname("127.0.0.1");
    mqttClient.setPort(port);
    mqttClient.setProtocolVersion(QMqttClient::MQTT_3_1_1);
    const QMqttTopicName topic(QString::fromStdString(terminal::protocol::MqttTopicRegistry::simulatedRobotStatus()));
    QTimer publishTimer;
    QProtobufSerializer serializer;
    constexpr std::array<unsigned, 5> healthValues{90, 90, 60, 30, 0};
    std::size_t sampleIndex = 0;
    QObject::connect(&publishTimer, &QTimer::timeout, &qtApplication, [&] {
        RobotDynamicStatus message;
        message.setCurrentHealth(healthValues[sampleIndex]);
        // 第 2、3 帧只发送血量，用于观察其他字段的独立过期与恢复。
        if (sampleIndex != 1 && sampleIndex != 2) {
            const auto step = static_cast<unsigned>(sampleIndex);
            message.setCurrentHeat(12.5f + step);
            message.setLastProjectileFireRate(18.25f + step);
            message.setReserved(0);
            message.setCurrentBufferEnergy(50 - step);
            message.setCurrentExperience(120 + step);
            message.setExperienceForUpgrade(80 - step);
            message.setTotalProjectilesFired(25 + step);
            message.setRemainingAmmo(75 - step);
            message.setIsOutOfCombat(step == 0);
            message.setOutOfCombatCountdown(step == 0 ? 0 : 5 - step);
            message.setCanRemoteHeal(step == 3);
            message.setCanRemoteAmmo(step == 0);
        }
        if (mqttClient.publish(topic, message.serialize(&serializer), 0, false) < 0) {
            qCritical() << "MQTT publish failed";
            qtApplication.exit(1);
            return;
        }
        qInfo() << (message.hasRemainingAmmo() ? "full" : "health only") << "current_health =" << message.currentHealth();
        sampleIndex = (sampleIndex + 1) % healthValues.size();
    });
    QObject::connect(&mqttClient, &QMqttClient::connected, &qtApplication, [&] { publishTimer.start(1000); });
    QObject::connect(&mqttClient, &QMqttClient::disconnected, &qtApplication, [&] {
        qWarning() << "Local broker disconnected. Start the broker before the simulator.";
        qtApplication.exit(1);
    });
    mqttClient.connectToHost();
    return qtApplication.exec();
}
