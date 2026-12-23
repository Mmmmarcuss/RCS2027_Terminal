// 在主事件循环内分发已解析的更新。一个实例对应一个终端绑定。
#pragma once
#include "StateReader.h"
namespace terminal::state_management {
struct TopicStatistics {
    std::uint64_t receivedCount{}, decodedCount{}, decodeErrorCount{}, appliedCount{}, rejectedCount{}, pendingCount{}, fieldErrorCount{};
    std::optional<MonotonicTimePoint> lastReceivedAt, lastAppliedAt;
    std::vector<MonotonicTimePoint> recent;
    std::size_t receivedHz(MonotonicTimePoint now) const;
    void received(MonotonicTimePoint now);
};
class StateUpdateDispatcher {
public:
    StateUpdateDispatcher(RobotStateStore& robots, MatchStateStore& match, BattlefieldStateStore& battlefield,
                          StateReader& reader) : robots_(robots), match_(match), battlefield_(battlefield), reader_(reader) {}
    void configure(RobotId id, Milliseconds robotTimeout);
    void setSession(SessionGeneration generation, bool connected);
    bool accepts(const DataSourceInfo& source) const;
    bool apply(const StateUpdate& update);
    void tick(MonotonicTimePoint now);
private:
    RobotStateStore& robots_;
    MatchStateStore& match_;
    BattlefieldStateStore& battlefield_;
    StateReader& reader_;
    std::optional<MonotonicTimePoint> roundStart_;
    RobotId boundRobot_{};
    SessionGeneration generation_{};
    bool connected_=false;
    DataExpiryPolicy robotPolicy_=DataExpiryPolicy::graded(Milliseconds(500));
    DataExpiryPolicy matchPolicy_=DataExpiryPolicy::graded(Milliseconds(1000));
    DataExpiryPolicy positionPolicy_=DataExpiryPolicy::graded(Milliseconds(5000));
};
}
