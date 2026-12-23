// 保存当前比赛状态，由统一入口在主线程写入。
#pragma once
#include "FieldUpdate.h"
#include <map>
namespace terminal::state_management {
class MatchStateStore {
public:
    bool apply(const MatchUpdate& update, FieldChanges& changes);
    bool expireFields(const DataExpiryPolicy& policy, MonotonicTimePoint now, bool offline);
    MatchSnapshot snapshot() const { return state_; }
private:
    MatchSnapshot state_;
    std::optional<MonotonicTimePoint> lastUpdate_;
};
}
