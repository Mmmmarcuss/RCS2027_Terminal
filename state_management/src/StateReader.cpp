// 用途：汇总状态快照并管理订阅，展示层只持有 IStateReader。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/state_management/StateReader.h"

namespace terminal::state_management {
StateReader::StateReader(const RobotStateStore& robotStateStore) : robotStateStore_(robotStateStore) {}

StateSnapshot StateReader::snapshot() const {
    StateSnapshot currentState;
    currentState.stateRevision = stateRevision_;
    currentState.robotSnapshots = robotStateStore_.snapshots();
    return currentState;
}

SubscriptionId StateReader::subscribe(StateObserver observer) {
    if (!observer) return 0;
    const auto subscriptionId = nextSubscriptionId_++;
    observers_.emplace(subscriptionId, std::move(observer));
    return subscriptionId;
}

void StateReader::unsubscribe(SubscriptionId subscriptionId) {
    observers_.erase(subscriptionId);
}

void StateReader::notifyStateChanged() {
    ++stateRevision_;
    const auto currentState = snapshot();
    // 允许回调取消自己或下一位订阅者。
    const auto pending = observers_;
    for (const auto& [subscriptionId, observer] : pending)
        if (observers_.count(subscriptionId)) observer(currentState);
}
}
