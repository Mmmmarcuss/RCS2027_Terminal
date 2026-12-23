// 只合并本次有效字段，缺失字段保留原接收时间。
#include "terminal/state_management/MatchStateStore.h"
namespace terminal::state_management {
bool MatchStateStore::apply(const MatchUpdate& update, FieldChanges& changes) {
    const auto time=update.sourceInfo.receivedAt;
    if (!time || (lastUpdate_ && *time < *lastUpdate_)) return false;
    auto& state=state_;
    // 局次变化清理旧局。阶段切换时只清理阶段相关字段，保留比分。
    if (update.currentRound && state.currentRound.value && update.currentRound!=state.currentRound.value) {
        state={};
        changes.valueChanged=true;
    }
    if (update.stageCode && update.stageCode!=state.stageCode.value) {
        state.remainingSeconds={};
        state.elapsedSeconds={};
        state.isPaused={};
        state.gameResult={};
        state.endReason={};
    }
    bool accepted=false;
    accepted |= mergeField(state.currentRound,update.currentRound,update.sourceInfo,changes);
    accepted |= mergeField(state.totalRounds,update.totalRounds,update.sourceInfo,changes);
    accepted |= mergeField(state.redScore,update.redScore,update.sourceInfo,changes);
    accepted |= mergeField(state.blueScore,update.blueScore,update.sourceInfo,changes);
    accepted |= mergeField(state.stageCode,update.stageCode,update.sourceInfo,changes);
    accepted |= mergeField(state.remainingSeconds,update.remainingSeconds,update.sourceInfo,changes);
    accepted |= mergeField(state.elapsedSeconds,update.elapsedSeconds,update.sourceInfo,changes);
    accepted |= mergeField(state.isPaused,update.isPaused,update.sourceInfo,changes);
    if (state.stageCode.value==5) {
        if (update.gameResult && *update.gameResult<=2)
            accepted |= mergeField(state.gameResult,update.gameResult,update.sourceInfo,changes);
        if (update.endReason && *update.endReason>=1 && *update.endReason<=7)
            accepted |= mergeField(state.endReason,update.endReason,update.sourceInfo,changes);
    }
    if (accepted) lastUpdate_=time;
    return accepted;
}
bool MatchStateStore::expireFields(const DataExpiryPolicy& policy, MonotonicTimePoint now, bool offline) {
    bool changed=false;
    auto& state=state_;
    changed |= refreshAge(state.currentRound,policy,now,offline);
    changed |= refreshAge(state.totalRounds,policy,now,offline);
    changed |= refreshAge(state.redScore,policy,now,offline);
    changed |= refreshAge(state.blueScore,policy,now,offline);
    changed |= refreshAge(state.stageCode,policy,now,offline);
    changed |= refreshAge(state.remainingSeconds,policy,now,offline);
    changed |= refreshAge(state.elapsedSeconds,policy,now,offline);
    changed |= refreshAge(state.isPaused,policy,now,offline);
    changed |= refreshAge(state.gameResult,policy,now,offline);
    changed |= refreshAge(state.endReason,policy,now,offline);
    return changed;
}
}
