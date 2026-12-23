// 只合并本次有效字段，缺失字段保留原接收时间。
#include "terminal/state_management/BattlefieldStateStore.h"
namespace terminal::state_management {
bool BattlefieldStateStore::apply(const RobotPositionUpdate& update, FieldChanges& changes) {
    if (!update.robotId.value) return false;
    auto [it,inserted]=positions_.try_emplace(update.robotId.value);
    auto& state=it->second;
    if (!inserted && (state.coordinateFrame.frameId!=update.coordinateFrame.frameId ||
        state.coordinateFrame.calibrationVersion!=update.coordinateFrame.calibrationVersion)) return false;
    bool accepted=false;
    accepted |= mergeField(state.position,update.position,update.sourceInfo,changes);
    accepted |= mergeField(state.yawRadians,update.yawRadians,update.sourceInfo,changes);
    if (accepted) {
        state.robotId=update.robotId;
        state.coordinateFrame=update.coordinateFrame;
    } else if (inserted) positions_.erase(it);
    return accepted;
}
bool BattlefieldStateStore::expireFields(const DataExpiryPolicy& policy, MonotonicTimePoint now, bool offline) {
    bool changed=false;
    for (auto& entry:positions_) {
        auto& state=entry.second;
        changed |= refreshAge(state.position,policy,now,offline);
        changed |= refreshAge(state.yawRadians,policy,now,offline);
    }
    return changed;
}
std::vector<RobotPositionSnapshot> BattlefieldStateStore::snapshots() const {
    std::vector<RobotPositionSnapshot> result;
    for (const auto& entry:positions_) result.push_back(entry.second);
    return result;
}
}
