// 用途：汇总状态快照并管理订阅，展示层只持有 IStateReader。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/state_management/StateReader.h"

namespace terminal::state_management {
StateReader::StateReader(const RobotStateStore& robotStateStore) : robotStateStore_(robotStateStore) {}

StateSnapshot StateReader::snapshot() const {
    StateSnapshot currentState;
    currentState.stateRevision = stateRevision_;
    currentState.robotSnapshots = robotStateStore_.snapshots();
    if (match_) currentState.matchSnapshot=match_->snapshot();
    if (battlefield_) {
        currentState.robotPositions=battlefield_->snapshots();
        currentState.map=battlefield_->mapSnapshot();
    }
    return currentState;
}

SubscriptionId StateReader::subscribe(StateObserver observer) {
    if (!observer) return 0;
    const auto subscriptionId = nextSubscriptionId_++;
    observers_.emplace(subscriptionId, std::move(observer));
    return subscriptionId;
}

void StateReader::unsubscribe(SubscriptionId subscriptionId) {
    changeObservers_.erase(subscriptionId);
    observers_.erase(subscriptionId);
}

SubscriptionId StateReader::subscribeChanges(StateCategory category, ChangeObserver observer) {
    if (!observer) return 0;
    auto id=nextSubscriptionId_++;
    changeObservers_.emplace(id,std::make_pair(category,std::move(observer)));
    return id;
}

void StateReader::notifyStateChanged(StateChange change) {
    change.revision=++stateRevision_;
    const auto listeners=changeObservers_;
    for (const auto& [id,item]:listeners)
        if (changeObservers_.count(id) && (item.first==StateCategory::All ||
            change.category==StateCategory::All || item.first==change.category)) item.second(change);
    if (observers_.empty()) return;
    const auto currentState = snapshot();
    // 允许回调取消自己或下一位订阅者。
    const auto pending = observers_;
    for (const auto& [subscriptionId, observer] : pending)
        if (observers_.count(subscriptionId)) observer(currentState);
}
}
