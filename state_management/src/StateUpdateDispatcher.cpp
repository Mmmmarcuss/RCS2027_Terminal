// 接收时间由通信层记录。断开立即失效，重连仅恢复新消息携带的字段。
#include "terminal/state_management/StateUpdateDispatcher.h"
#include <algorithm>
namespace terminal::state_management {
std::size_t TopicStatistics::receivedHz(MonotonicTimePoint now) const {
    return std::count_if(recent.begin(),recent.end(),[now](auto time){return now-time<std::chrono::seconds(1);});
}
void TopicStatistics::received(MonotonicTimePoint now) {
    ++receivedCount;
    ++pendingCount;
    lastReceivedAt=now;
    recent.erase(recent.begin(),std::upper_bound(recent.begin(),recent.end(),now-std::chrono::seconds(1)));
    recent.push_back(now);
}
void StateUpdateDispatcher::configure(RobotId id, Milliseconds timeout) {
    if (boundRobot_ != id) {
        robots_={};
        match_={};
        battlefield_={};
        roundStart_.reset();
        boundRobot_=id;
        connected_=false;
        reader_.notifyStateChanged();
    }
    robotPolicy_=DataExpiryPolicy::graded(timeout);
}
void StateUpdateDispatcher::setSession(SessionGeneration generation,bool connected) {
    if (generation<generation_) return;
    if (generation!=generation_ || !connected) {
        connected_=false;
        tick(std::chrono::steady_clock::now());
    }
    generation_=generation;
    connected_=connected;
}
bool StateUpdateDispatcher::accepts(const DataSourceInfo& source) const {
    return connected_ && boundRobot_.value && source.receivedAt && source.sourceRobotId &&
        (!roundStart_ || *source.receivedAt >= *roundStart_) &&
        *source.sourceRobotId==boundRobot_ && source.sessionGeneration==generation_;
}
bool StateUpdateDispatcher::apply(const StateUpdate& update) {
    if (roundStart_) {
        const auto time=std::visit([](const auto& item){ return item.sourceInfo.receivedAt; },update);
        if (time && *time < *roundStart_) return false;
    }
    StateChange change;
    bool accepted=false;
    if (auto robot=std::get_if<RobotDynamicUpdate>(&update)) {
        if (!accepts(robot->sourceInfo) || robot->robotId!=boundRobot_) return false;
        change.category=StateCategory::Robot;
        change.robotId=robot->robotId;
        accepted=robots_.applyDynamicUpdate(*robot,&change.fields);
    } else if (auto match=std::get_if<MatchUpdate>(&update)) {
        if (!accepts(match->sourceInfo)) return false;
        change.category=StateCategory::Match;
        const auto previous=match_.snapshot().currentRound.value;
        accepted=match_.apply(*match,change.fields);
        if (accepted && previous && match->currentRound && previous!=match->currentRound) {
            roundStart_=match->sourceInfo.receivedAt;
            robots_={};
            battlefield_={};
            change.category=StateCategory::All;
        }
    } else if (auto position=std::get_if<RobotPositionUpdate>(&update)) {
        if (!accepts(position->sourceInfo)) return false;
        change.category=StateCategory::Position;
        change.robotId=position->robotId;
        accepted=battlefield_.apply(*position,change.fields);
    } else if (auto map=std::get_if<MapUpdate>(&update)) {
        if (!accepts(map->sourceInfo)) return false;
        change.category=StateCategory::Position;
        accepted=battlefield_.apply(*map,change.fields);
    }
    if (change.fields.visible()) reader_.notifyStateChanged(change);
    return accepted;
}
void StateUpdateDispatcher::tick(MonotonicTimePoint now) {
    const bool robot=robots_.expireFields(robotPolicy_,now,!connected_);
    const bool match=match_.expireFields(matchPolicy_,now,!connected_);
    const bool position=battlefield_.expireFields(positionPolicy_,now,!connected_);
    if (robot) reader_.notifyStateChanged({StateCategory::Robot,boundRobot_,{false,true}});
    if (match) reader_.notifyStateChanged({StateCategory::Match,{}, {false,true}});
    if (position) reader_.notifyStateChanged({StateCategory::Position,{}, {false,true}});
}
}
