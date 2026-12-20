// 用途：本机逐秒发送下行样本，并解码上行指令。
// 开发说明：第一个参数可指定本机端口；关闭本进程即可观察数据过期。
#include "terminal/protocol/MqttTopicRegistry.h"
#include "robomaster2027.qpb.h"
#include <QCoreApplication>
#include <QMqttClient>
#include <QProtobufSerializer>
#include <QTimer>
#include <QDebug>
#include <array>
#include <QMqttSubscription>
#include <QProtobufJsonSerializer>


namespace {
using Registry = terminal::protocol::MqttTopicRegistry;
template<class Packet>
void publishSample(QMqttClient& client, const char* name, const Packet& packet) {
    QProtobufSerializer serializer;
    client.publish(QMqttTopicName(QString::fromStdString(Registry::wireTopic(name, true))),
                   packet.serialize(&serializer), 0, false);
}

template<class Packet>
void observe(QMqttClient& client, const char* name) {
    auto* sub = client.subscribe(QMqttTopicFilter(QString::fromStdString(Registry::wireTopic(name, true))), 1);
    if (!sub) return;
    QObject::connect(sub, &QMqttSubscription::messageReceived, &client, [name](const QMqttMessage& message) {
        Packet packet;
        QProtobufSerializer serializer;
        QProtobufJsonSerializer json;
        if (!message.retain() && packet.deserialize(&serializer, message.payload()))
            qInfo().noquote() << "received" << name << packet.serialize(&json);
    });
}

void sendOtherSamples(QMqttClient& client) {
    {
        GameStatus sample;
        sample.setCurrentRound(1);
        sample.setTotalRounds(1);
        sample.setRedScore(1);
        sample.setBlueScore(1);
        sample.setCurrentStage(1);
        sample.setStageCountdownSec(1);
        sample.setStageElapsedSec(1);
        sample.setIsPaused(true);
        sample.setGameResult(1);
        sample.setEndReason(1);
        publishSample(client, "GameStatus", sample);
    }
    {
        GlobalUnitStatus sample;
        sample.setBaseHealth(1);
        sample.setBaseStatus(1);
        sample.setBaseShield(1);
        sample.setOutpostRHealth(1);
        sample.setOutpostRStatus(1);
        sample.setEnemyBaseHealth(1);
        sample.setEnemyBaseStatus(1);
        sample.setEnemyBaseShield(1);
        sample.setOutpostBHealth(1);
        sample.setOutpostBStatus(1);
        sample.setRobotHealth(QtProtobuf::uint32List(1, 1));
        sample.setRobotBullets(QtProtobuf::int32List(1, 1));
        sample.setTotalDamageAlly(1);
        sample.setTotalDamageEnemy(1);
        sample.setTotalCPAlly(1);
        sample.setTotalCPEnemy(1);
        publishSample(client, "GlobalUnitStatus", sample);
    }
    {
        GlobalLogisticsStatus sample;
        sample.setRemainingEconomy(1);
        sample.setTotalEconomyObtained(1);
        sample.setTechLevel(1);
        sample.setEncryptionLevel(1);
        publishSample(client, "GlobalLogisticsStatus", sample);
    }
    {
        GlobalSpecialMechanism sample;
        sample.setMechanismId(QtProtobuf::uint32List(1, 1));
        sample.setMechanismTimeSec(QtProtobuf::int32List(1, 1));
        publishSample(client, "GlobalSpecialMechanism", sample);
    }
    {
        Event sample;
        sample.setEventId(1);
        sample.setParam(QStringLiteral("sample"));
        publishSample(client, "Event", sample);
    }
    {
        RobotInjuryStat sample;
        sample.setTotalDamage(1);
        sample.setCollisionDamage(1);
        sample.setSmallProjectileDamage(1);
        sample.setLargeProjectileDamage(1);
        sample.setDartSplashDamage(1);
        sample.setModuleOfflineDamage(1);
        sample.setOfflineDamage(1);
        sample.setPenaltyDamage(1);
        sample.setServerKillDamage(1);
        sample.setKillerId(1);
        publishSample(client, "RobotInjuryStat", sample);
    }
    {
        RobotRespawnStatus sample;
        sample.setIsPendingRespawn(true);
        sample.setTotalRespawnProgress(1);
        sample.setCurrentRespawnProgress(1);
        sample.setCanFreeRespawn(true);
        sample.setGoldCostForRespawn(1);
        sample.setCanPayForRespawn(true);
        publishSample(client, "RobotRespawnStatus", sample);
    }
    {
        RobotStaticStatus sample;
        sample.setConnectionState(1);
        sample.setFieldState(1);
        sample.setAliveState(1);
        sample.setRobotId(1);
        sample.setRobotType(1);
        sample.setPerformanceSystemShooter(1);
        sample.setPerformanceSystemChassis(1);
        sample.setLevel(1);
        sample.setMaxHealth(1);
        sample.setMaxHeat(1);
        sample.setHeatCooldownRate(1.5f);
        sample.setMaxPower(1);
        sample.setMaxBufferEnergy(1);
        sample.setMaxChassisEnergy(1);
        publishSample(client, "RobotStaticStatus", sample);
    }
    {
        RobotModuleStatus sample;
        sample.setPowerManager(1);
        sample.setRfid(1);
        sample.setLightStrip(1);
        sample.setSmallShooter(1);
        sample.setBigShooter(1);
        sample.setUwb(1);
        sample.setArmor(1);
        sample.setVideoTransmission(1);
        sample.setCapacitor(1);
        sample.setMainController(1);
        sample.setModular42mm(1);
        publishSample(client, "RobotModuleStatus", sample);
    }
    {
        RobotPosition sample;
        sample.setX(1.5f);
        sample.setY(1.5f);
        sample.setZ(1.5f);
        sample.setYaw(1.5f);
        sample.setRobotId(1);
        publishSample(client, "RobotPosition", sample);
    }
    {
        Buff sample;
        sample.setRobotId(1);
        sample.setBuffType(1);
        sample.setBuffLevel(1);
        sample.setBuffMaxTime(1);
        sample.setBuffLeftTime(1);
        publishSample(client, "Buff", sample);
    }
    {
        PenaltyInfo sample;
        sample.setPenaltyType(1);
        sample.setPenaltyEffectSec(1);
        sample.setTotalPenaltyNum(1);
        publishSample(client, "PenaltyInfo", sample);
    }
    {
        RobotPathPlanInfo sample;
        sample.setIntention(1);
        sample.setStartPosX(1);
        sample.setStartPosY(1);
        sample.setOffsetX(QtProtobuf::int32List(49, 1));
        sample.setOffsetY(QtProtobuf::int32List(49, 1));
        sample.setSenderId(1);
        publishSample(client, "RobotPathPlanInfo", sample);
    }
    {
        MapClickInfo sample;
        sample.setIsSendAll(1);
        sample.setRobotId(QByteArray::fromHex("01070000000000"));
        sample.setMode(1);
        sample.setEnemyId(1);
        sample.setAscii(1);
        sample.setType(1);
        sample.setMapX(1.5f);
        sample.setMapY(1.5f);
        publishSample(client, "MapClickInfo", sample);
    }
    {
        RadarInfoToClient sample;
        sample.setRadarSingleRobotInfo(QtProtobuf::uint32List(24, 1));
        publishSample(client, "RadarInfoToClient", sample);
    }
    {
        CustomByteBlock sample;
        sample.setData(QByteArray::fromHex("01070000000000"));
        publishSample(client, "CustomByteBlock", sample);
    }
    {
        TechCoreMotionStateSync sample;
        sample.setMaximumDifficultyLevel(1);
        sample.setBasicState(1);
        sample.setPutinState(1);
        sample.setMoveState(1);
        sample.setRotateState(1);
        sample.setEnemyCoreStatus(1);
        sample.setRemainTimeAll(1);
        sample.setRemainTimeStep(1);
        publishSample(client, "TechCoreMotionStateSync", sample);
    }
    {
        RobotPerformanceSelectionSync sample;
        sample.setShooter(1);
        sample.setChassis(1);
        sample.setSentryControl(1);
        publishSample(client, "RobotPerformanceSelectionSync", sample);
    }
    {
        RuneStatusSync sample;
        sample.setRuneStatus(1);
        sample.setActivatedArms(1);
        sample.setAverageRings(1.5f);
        publishSample(client, "RuneStatusSync", sample);
    }
    {
        SentryStatusSync sample;
        sample.setPostureId(1);
        sample.setIsWeakened(true);
        sample.setIsPowered(true);
        publishSample(client, "SentryStatusSync", sample);
    }
    {
        DartSelectTargetStatusSync sample;
        sample.setTargetId(1);
        sample.setOpen(1);
        publishSample(client, "DartSelectTargetStatusSync", sample);
    }
    {
        SentryCtrlResult sample;
        sample.setCommandId(1);
        sample.setResultCode(0);
        publishSample(client, "SentryCtrlResult", sample);
    }
}
}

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
        sendOtherSamples(mqttClient);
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
    QObject::connect(&mqttClient, &QMqttClient::connected, &qtApplication, [&] {
        observe<KeyboardMouseControl>(mqttClient, "KeyboardMouseControl");
        observe<CustomControl>(mqttClient, "CustomControl");
        observe<MapClickCmd>(mqttClient, "MapClickCmd");
        observe<AssemblyCommand>(mqttClient, "AssemblyCommand");
        observe<RobotPerformanceSelectionCommand>(mqttClient, "RobotPerformanceSelectionCommand");
        observe<CommonCommand>(mqttClient, "CommonCommand");
        observe<RuneActivateCommand>(mqttClient, "RuneActivateCommand");
        observe<DartCommand>(mqttClient, "DartCommand");
        observe<SentryCtrlCommand>(mqttClient, "SentryCtrlCommand");
        publishTimer.start(1000);
    });
    QObject::connect(&mqttClient, &QMqttClient::disconnected, &qtApplication, [&] {
        qWarning() << "Local broker disconnected. Start the broker before the simulator.";
        qtApplication.exit(1);
    });
    mqttClient.connectToHost();
    return qtApplication.exec();
}
