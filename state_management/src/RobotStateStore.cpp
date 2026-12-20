// 用途：按机器人编号合并本次更新，保留缺失字段的旧值。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/state_management/RobotStateStore.h"

namespace terminal::state_management {
namespace {
template<class T>
bool mergeField(FieldState<T>& field, const std::optional<T>& value, const DataSourceInfo& sourceInfo) {
    if (!value.has_value()) return false;
    auto& validity = field.sourceAndValidity;
    if (validity.lastValidReceivedAt && *sourceInfo.receivedAt < *validity.lastValidReceivedAt)
        return false;

    // 同值也刷新时间，0 和 false 都是有效数据。
    field.value = value;
    validity.sourceInfo = sourceInfo;
    validity.lastValidReceivedAt = sourceInfo.receivedAt;
    validity.freshness = DataFreshness::Fresh;
    validity.lastError.reset();
    return true;
}
}

bool RobotStateStore::applyDynamicUpdate(const RobotDynamicUpdate& robotUpdate) {
    const auto& sourceInfo = robotUpdate.sourceInfo;
    if (!robotUpdate.robotId.value || !sourceInfo.receivedAt
        || (sourceInfo.sourceRobotId && *sourceInfo.sourceRobotId != robotUpdate.robotId))
        return false;

    const auto robotId = robotUpdate.robotId.value;
    const auto previous = latestSessionByRobot_.find(robotId);
    if (previous != latestSessionByRobot_.end() && sourceInfo.sessionGeneration < previous->second)
        return false;

    auto [position, inserted] = robotStateTable_.try_emplace(robotId);
    auto& storedState = position->second;
    bool changed = false;
    changed |= mergeField(storedState.currentHealth, robotUpdate.currentHealth, sourceInfo);
    changed |= mergeField(storedState.currentHeat, robotUpdate.currentHeat, sourceInfo);
    changed |= mergeField(storedState.lastProjectileFireRate, robotUpdate.lastProjectileFireRate, sourceInfo);
    changed |= mergeField(storedState.reserved, robotUpdate.reserved, sourceInfo);
    changed |= mergeField(storedState.currentBufferEnergy, robotUpdate.currentBufferEnergy, sourceInfo);
    changed |= mergeField(storedState.currentExperience, robotUpdate.currentExperience, sourceInfo);
    changed |= mergeField(storedState.experienceForUpgrade, robotUpdate.experienceForUpgrade, sourceInfo);
    changed |= mergeField(storedState.totalProjectilesFired, robotUpdate.totalProjectilesFired, sourceInfo);
    changed |= mergeField(storedState.remainingAmmo, robotUpdate.remainingAmmo, sourceInfo);
    changed |= mergeField(storedState.isOutOfCombat, robotUpdate.isOutOfCombat, sourceInfo);
    changed |= mergeField(storedState.outOfCombatCountdown, robotUpdate.outOfCombatCountdown, sourceInfo);
    changed |= mergeField(storedState.canRemoteHeal, robotUpdate.canRemoteHeal, sourceInfo);
    changed |= mergeField(storedState.canRemoteAmmo, robotUpdate.canRemoteAmmo, sourceInfo);
    if (changed) {
        storedState.robotId = robotUpdate.robotId;
        latestSessionByRobot_[robotId] = sourceInfo.sessionGeneration;
    } else if (inserted) {
        robotStateTable_.erase(position);
    }
    return changed;
}

bool RobotStateStore::expireFields(const DataExpiryPolicy& policy, MonotonicTimePoint now) {
    bool changed = false;
    auto expire = [&](auto& field) {
        auto& validity = field.sourceAndValidity;
        if (policy.hasExpired(validity, now)) {
            validity.freshness = DataFreshness::Stale;
            changed = true;
        }
    };
    for (auto& entry : robotStateTable_) {
        auto& storedState = entry.second;
        expire(storedState.currentHealth);
        expire(storedState.currentHeat);
        expire(storedState.lastProjectileFireRate);
        expire(storedState.reserved);
        expire(storedState.currentBufferEnergy);
        expire(storedState.currentExperience);
        expire(storedState.experienceForUpgrade);
        expire(storedState.totalProjectilesFired);
        expire(storedState.remainingAmmo);
        expire(storedState.isOutOfCombat);
        expire(storedState.outOfCombatCountdown);
        expire(storedState.canRemoteHeal);
        expire(storedState.canRemoteAmmo);
    }
    return changed;
}

RobotDynamicSnapshot RobotStateStore::snapshotFor(RobotId robotId) const {
    const auto found = robotStateTable_.find(robotId.value);
    if (found != robotStateTable_.end()) return found->second;
    RobotDynamicSnapshot unknownSnapshot;
    unknownSnapshot.robotId = robotId;
    return unknownSnapshot;
}

std::vector<RobotDynamicSnapshot> RobotStateStore::snapshots() const {
    std::vector<RobotDynamicSnapshot> robotSnapshots;
    for (const auto& entry : robotStateTable_) robotSnapshots.push_back(entry.second);
    return robotSnapshots;
}
}
