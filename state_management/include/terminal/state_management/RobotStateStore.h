// 用途：按机器人编号合并本次更新，保留缺失字段的旧值。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "FieldUpdate.h"
#include "terminal/StateTypes.h"
#include <map>

namespace terminal::state_management {
class RobotStateStore {
public:
    bool applyDynamicUpdate(const RobotDynamicUpdate& robotUpdate, FieldChanges* changes = nullptr);
    bool expireFields(const DataExpiryPolicy& policy, MonotonicTimePoint now, bool offline = false);
    RobotDynamicSnapshot snapshotFor(RobotId robotId) const;
    std::vector<RobotDynamicSnapshot> snapshots() const;
private:
    std::map<std::uint32_t, SessionGeneration> latestSessionByRobot_;
    std::map<std::uint32_t, RobotDynamicSnapshot> robotStateTable_;
};
}
