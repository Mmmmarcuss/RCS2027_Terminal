// 用途：使用固定字节验证解析，独立于模拟器的编码实现。
// 开发说明：字段缺失、零值、截断和旧消息必须走不同分支。
#include "terminal/protocol/ProtocolCodec.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include <QCoreApplication>
#include <stdexcept>

using namespace terminal;

int main(int argc, char** argv) {
    QCoreApplication qtApplication(argc, argv);
    protocol::ProtocolCodec protocolCodec;
    ReceivedMqttMessage message;
    message.topic = protocol::MqttTopicRegistry::simulatedRobotStatus();
    message.session.boundRobotId = RobotId{3};
    message.sourceInfo.sourceKind = DataSourceKind::Simulator;
    for (const auto health : {90, 0}) {
        message.payload = {0x08, static_cast<std::uint8_t>(health)};
        const auto decoded = protocolCodec.decode(message);
        const auto& update = std::get<RobotDynamicUpdate>(decoded.value().stateUpdates.at(0));
        if (update.currentHealth != health || update.robotId.value != 3) return 1;
    }
    message.payload = {0x48, 0x0a};
    const auto ammoOnly = protocolCodec.decode(message);
    const auto& ammo = std::get<RobotDynamicUpdate>(ammoOnly.value().stateUpdates.at(0));
    if (ammo.currentHealth || ammo.remainingAmmo != 10) return 2;

    // 对照协议 2.2.11，固定字节独立检查全部 13 个字段，包括非零保留值。
    message.payload = {0x08, 90, 0x15, 0, 0, 0x48, 0x41, 0x1d, 0, 0, 0x92, 0x41,
                       0x20, 7, 0x28, 50, 0x30, 120, 0x38, 80, 0x40, 25, 0x48, 75,
                       0x50, 1, 0x58, 0, 0x60, 0, 0x68, 1};
    const auto full = protocolCodec.decode(message);
    const auto& robotUpdate = std::get<RobotDynamicUpdate>(full.value().stateUpdates.at(0));
    if (robotUpdate.currentHealth != 90) return 10;
    if (robotUpdate.currentHeat != 12.5) return 11;
    if (robotUpdate.lastProjectileFireRate != 18.25) return 12;
    if (robotUpdate.reserved != 7) return 13;
    if (robotUpdate.currentBufferEnergy != 50) return 14;
    if (robotUpdate.currentExperience != 120) return 15;
    if (robotUpdate.experienceForUpgrade != 80) return 16;
    if (robotUpdate.totalProjectilesFired != 25) return 17;
    if (robotUpdate.remainingAmmo != 75) return 18;
    if (robotUpdate.isOutOfCombat != true) return 19;
    if (robotUpdate.outOfCombatCountdown != 0) return 20;
    if (robotUpdate.canRemoteHeal != false) return 21;
    if (robotUpdate.canRemoteAmmo != true) return 22;
    message.payload = {0x08, 42, 0x15, 0, 0, 0xc0, 0x7f};
    const auto partial = protocolCodec.decode(message);
    const auto& validFields = std::get<RobotDynamicUpdate>(partial.value().stateUpdates.at(0));
    if (partial.value().fieldErrors.size() != 1 || validFields.currentHeat || validFields.currentHealth != 42)
        return 23;
    message.payload = {0x48, 0xff, 0xff, 0xff, 0xff, 0x0f};
    const auto maximum = protocolCodec.decode(message);
    if (std::get<RobotDynamicUpdate>(maximum.value().stateUpdates.at(0)).remainingAmmo != 4294967295u)
        return 24;
    message.payload = {0x08};
    if (protocolCodec.decode(message).error().code != OperationErrorCode::InvalidPayload) return 3;
    message.payload = {0x08, 0x5a};
    message.isRetained = true;
    if (protocolCodec.decode(message).ok()) return 4;
    message.isRetained = false;
    message.session.boundRobotId = {};
    if (protocolCodec.decode(message).ok()) return 5;
    message.session.boundRobotId = RobotId{3};
    message.topic = "unregistered";
    if (protocolCodec.decode(message).ok()) return 6;

    message.session.runMode = RunMode::Competition;
    message.sourceInfo.sourceKind = DataSourceKind::Official;
    message.topic = "GameStatus";
    message.payload = {8,1,16,3,24,0,32,2,40,5,48,0,56,42,64,0,72,2,80,3};
    const auto game = protocolCodec.decode(message);
    if (!game.ok() || std::get<MatchUpdate>(game.value().stateUpdates.at(0)).redScore != 0
        || game.value().fieldsJson.find("redScore") == std::string::npos) return 30;
    const auto& match=std::get<MatchUpdate>(game.value().stateUpdates.at(0));
    if (match.currentRound!=1 || match.totalRounds!=3 || match.blueScore!=2 ||
        match.stageCode!=5 || match.remainingSeconds!=0 || match.elapsedSeconds!=42 ||
        match.isPaused!=false || match.gameResult!=2 || match.endReason!=3) return 60;
    message.topic = "CustomByteBlock";
    message.payload = {10, 0xad, 2};
    message.payload.resize(304, 1);
    if (protocolCodec.decode(message).ok()) return 31;
    message.topic = "RobotPathPlanInfo";
    message.payload = {32, 1};
    if (protocolCodec.decode(message).ok()) return 32;
    message.topic = "CommonCommand";
    if (protocolCodec.decode(message).ok()) return 33;
    CommandIntent intent;
    intent.payload = CommonCommandIntent{1, 10};
    const auto encoded = protocolCodec.encode(intent);
    if (!encoded.ok() || encoded.value().topic != "CommonCommand"
        || encoded.value().payload != ByteBuffer{8, 1, 16, 10}) return 34;
    intent.payload = CustomControlIntent{ByteBuffer(61)};
    if (protocolCodec.encode(intent).ok()) return 35;
    intent.payload = CustomControlIntent{ByteBuffer(60)};
    if (!protocolCodec.encode(intent).ok()) return 36;
    KeyboardMouseIntent keyboard;
    keyboard.keyboardMask = 65536;
    intent.payload = keyboard;
    if (protocolCodec.encode(intent).ok()) return 37;
    intent.payload = SentryIntent{2};
    if (protocolCodec.encode(intent).ok()) return 38;
}
