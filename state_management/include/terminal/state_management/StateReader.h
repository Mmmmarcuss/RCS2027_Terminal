// 用途：汇总状态快照并管理订阅，展示层只持有 IStateReader。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "RobotStateStore.h"
#include "terminal/interfaces/IStateReader.h"

namespace terminal::state_management {
class StateReader final : public IStateReader {
public:
    explicit StateReader(const RobotStateStore& robotStateStore);
    StateSnapshot snapshot() const override;
    SubscriptionId subscribe(StateObserver observer) override;
    void unsubscribe(SubscriptionId subscriptionId) override;
    void notifyStateChanged();
private:
    const RobotStateStore& robotStateStore_;
    StateRevision stateRevision_ = 0;
    SubscriptionId nextSubscriptionId_ = 1;
    std::map<SubscriptionId, StateObserver> observers_;
};
}
