// 用途：检查模拟消息身份并解析 RobotDynamicStatus 的 13 个可选字段。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/protocol/ProtocolCodec.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include "robomaster2027.qpb.h"
#include <QProtobufSerializer>
#include <cmath>

namespace terminal::protocol {
OperationResult<DecodedMessageContents> ProtocolCodec::decode(const ReceivedMqttMessage& message) const {
    using DecodeResult = OperationResult<DecodedMessageContents>;
    if (message.topic != MqttTopicRegistry::simulatedRobotStatus())
        return DecodeResult::failure({OperationErrorCode::Unsupported, "Unknown topic"});
    if (message.session.runMode != RunMode::Simulation || !message.session.boundRobotId.value
        || message.sourceInfo.sourceKind != DataSourceKind::Simulator
        || message.sourceInfo.sessionGeneration != message.session.sessionGeneration)
        return DecodeResult::failure({OperationErrorCode::WrongSession, "Invalid simulation session"});
    if (message.isRetained)
        return DecodeResult::failure({OperationErrorCode::StaleData, "Retained sample ignored"});

    RobotDynamicStatus status;
    QProtobufSerializer serializer;
    const QByteArray payload(reinterpret_cast<const char*>(message.payload.data()), message.payload.size());
    if (!status.deserialize(&serializer, payload))
        return DecodeResult::failure({OperationErrorCode::InvalidPayload, "Invalid RobotDynamicStatus"});

    DecodedMessageContents contents;
    RobotDynamicUpdate robotUpdate;
    robotUpdate.robotId = message.session.boundRobotId;
    robotUpdate.sourceInfo = message.sourceInfo;
    bool hasUpdate = false;

    // 浮点异常只丢弃当前字段，同包中的其他有效值仍然交给状态层。
    auto readFloat = [&](std::optional<float>& field, float value, const char* fieldName) {
        if (!std::isfinite(value)) {
            contents.fieldErrors.push_back({fieldName, {OperationErrorCode::InvalidPayload, "Non-finite float"}});
            return;
        }
        field = value;
        hasUpdate = true;
    };
    if (status.hasCurrentHealth()) {
        robotUpdate.currentHealth = status.currentHealth();
        hasUpdate = true;
    }
    if (status.hasCurrentHeat())
        readFloat(robotUpdate.currentHeat, status.currentHeat(), "current_heat");
    if (status.hasLastProjectileFireRate())
        readFloat(robotUpdate.lastProjectileFireRate, status.lastProjectileFireRate(), "last_projectile_fire_rate");
    if (status.hasReserved()) {
        robotUpdate.reserved = status.reserved();
        hasUpdate = true;
    }
    if (status.hasCurrentBufferEnergy()) {
        robotUpdate.currentBufferEnergy = status.currentBufferEnergy();
        hasUpdate = true;
    }
    if (status.hasCurrentExperience()) {
        robotUpdate.currentExperience = status.currentExperience();
        hasUpdate = true;
    }
    if (status.hasExperienceForUpgrade()) {
        robotUpdate.experienceForUpgrade = status.experienceForUpgrade();
        hasUpdate = true;
    }
    if (status.hasTotalProjectilesFired()) {
        robotUpdate.totalProjectilesFired = status.totalProjectilesFired();
        hasUpdate = true;
    }
    if (status.hasRemainingAmmo()) {
        robotUpdate.remainingAmmo = status.remainingAmmo();
        hasUpdate = true;
    }
    if (status.hasIsOutOfCombat()) {
        robotUpdate.isOutOfCombat = status.isOutOfCombat();
        hasUpdate = true;
    }
    if (status.hasOutOfCombatCountdown()) {
        robotUpdate.outOfCombatCountdown = status.outOfCombatCountdown();
        hasUpdate = true;
    }
    if (status.hasCanRemoteHeal()) {
        robotUpdate.canRemoteHeal = status.canRemoteHeal();
        hasUpdate = true;
    }
    if (status.hasCanRemoteAmmo()) {
        robotUpdate.canRemoteAmmo = status.canRemoteAmmo();
        hasUpdate = true;
    }
    if (hasUpdate) contents.stateUpdates.emplace_back(std::move(robotUpdate));
    return DecodeResult::success(std::move(contents));
}

OperationResult<EncodedMqttCommand> ProtocolCodec::encode(const CommandIntent&) const {
    return OperationResult<EncodedMqttCommand>::failure({OperationErrorCode::Unsupported, "Commands disabled"});
}
}
