// 用途：汇总状态快照并管理订阅，展示层只持有 IStateReader。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "RobotStateStore.h"
#include "MatchStateStore.h"
#include "BattlefieldStateStore.h"
#include "terminal/interfaces/IStateReader.h"

namespace terminal::state_management {
enum class StateCategory { All, Robot, Match, Position };
struct StateChange {
    StateCategory category = StateCategory::All;
    std::optional<RobotId> robotId;
    FieldChanges fields;
    StateRevision revision = 0;
};
using ChangeObserver = std::function<void(const StateChange&)>;
class StateReader final : public IStateReader {
public:
    explicit StateReader(const RobotStateStore& robotStateStore);
    StateSnapshot snapshot() const override;
    SubscriptionId subscribe(StateObserver observer) override;
    void unsubscribe(SubscriptionId subscriptionId) override;
    StateReader(const RobotStateStore& robots,const MatchStateStore& match,const BattlefieldStateStore& battlefield)
        : robotStateStore_(robots), match_(&match), battlefield_(&battlefield) {}
    MatchSnapshot matchSnapshot() const { return match_ ? match_->snapshot() : MatchSnapshot{}; }
    RobotDynamicSnapshot robotSnapshotFor(RobotId id) const { return robotStateStore_.snapshotFor(id); }
    SubscriptionId subscribeChanges(StateCategory category, ChangeObserver observer);
    void notifyStateChanged(StateChange change = {});
private:
    const RobotStateStore& robotStateStore_;
    const MatchStateStore* match_ = nullptr;
    const BattlefieldStateStore* battlefield_ = nullptr;
    std::map<SubscriptionId,std::pair<StateCategory,ChangeObserver>> changeObservers_;
    StateRevision stateRevision_ = 0;
    SubscriptionId nextSubscriptionId_ = 1;
    std::map<SubscriptionId, StateObserver> observers_;
};
}
