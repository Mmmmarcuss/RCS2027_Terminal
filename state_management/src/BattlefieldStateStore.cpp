// 只合并本次有效字段，缺失字段保留原接收时间。
#include "terminal/state_management/BattlefieldStateStore.h"
#include <algorithm>
namespace terminal::state_management {
bool BattlefieldStateStore::apply(const MapUpdate& update, FieldChanges& changes) {
    if (!update.sourceInfo.receivedAt) return false;
    const auto received = *update.sourceInfo.receivedAt;
    if (auto path = std::get_if<PlannedPath>(&update.content)) {
        if (!arena::isRobot(path->sender.value)) return false;
        auto& paths = map_.paths;
        auto prior = std::find_if(paths.begin(), paths.end(), [&](const auto& item) {
            return item.value.sender == path->sender;
        });
        if (prior == paths.end()) paths.push_back({*path,received});
        else if (prior->receivedAt <= received) *prior = {*path,received};
        else return false;
    } else if (auto radar = std::get_if<RadarScan>(&update.content)) {
        if (update.sourceInfo.sourceKind != DataSourceKind::Simulator ||
            (map_.radar && map_.radar->receivedAt > received)) return false;
        map_.radar = TimedMapItem<RadarScan>{*radar,received};
    } else {
        const auto& mark=std::get<MapMarkIntent>(update.content);
        if (!arena::validMark(mark)) return false;
        if (map_.marks.size() >= 32) map_.marks.erase(map_.marks.begin());
        map_.marks.push_back({mark,received});
    }
    changes.valueChanged=true;
    return true;
}

bool BattlefieldStateStore::apply(const RobotPositionUpdate& update, FieldChanges& changes) {
    if (!arena::isRobot(update.robotId.value)) return false;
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
    // 显示时限为本地策略，断线直接清除，不在新连接复用。
    auto prune = [&](auto& items,int seconds) {
        auto end=std::remove_if(items.begin(),items.end(),[&](const auto& item) {
            return offline || now-item.receivedAt >= std::chrono::seconds(seconds);
        });
        if (end==items.end()) return false;
        items.erase(end,items.end());
        return true;
    };
    bool changed=prune(map_.marks,5);
    changed |= prune(map_.paths,10);
    if (map_.radar && (offline || now-map_.radar->receivedAt >= std::chrono::seconds(3))) {
        map_.radar.reset();
        changed=true;
    }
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
