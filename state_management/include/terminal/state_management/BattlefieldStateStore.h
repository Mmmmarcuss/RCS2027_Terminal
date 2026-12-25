// 保存按机器人编号索引的位置，由统一入口在主线程写入。
#pragma once
#include "FieldUpdate.h"
#include <map>
namespace terminal::state_management {
class BattlefieldStateStore {
public:
    bool apply(const RobotPositionUpdate& update, FieldChanges& changes);
    bool apply(const MapUpdate& update, FieldChanges& changes);
    const MapSnapshot& mapSnapshot() const { return map_; }
    bool expireFields(const DataExpiryPolicy& policy, MonotonicTimePoint now, bool offline);
    std::vector<RobotPositionSnapshot> snapshots() const;
private:
    MapSnapshot map_;
    std::map<std::uint32_t,RobotPositionSnapshot> positions_;
};
}
