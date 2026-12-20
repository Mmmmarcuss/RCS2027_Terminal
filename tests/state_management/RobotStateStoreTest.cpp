// 用途：验证动态字段的存在性、单写入、独立编号及过期通知。
// 开发说明：人工推进时间，无需 Qt、网络或等待真实时间。
#include "terminal/state_management/StateReader.h"
#include <stdexcept>

using namespace terminal;
using namespace terminal::state_management;

void require(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}

int main() {
    RobotStateStore robotStateStore;
    StateReader stateReader(robotStateStore);
    const DataExpiryPolicy expiryPolicy(Milliseconds{5000});
    const MonotonicTimePoint startTime{};
    RobotDynamicUpdate robotUpdate;
    robotUpdate.robotId = RobotId{3};
    robotUpdate.sourceInfo.receivedAt = startTime;
    robotUpdate.sourceInfo.sessionGeneration = 2;
    require(!robotStateStore.applyDynamicUpdate(robotUpdate), "absent value");
    require(stateReader.snapshot().robotSnapshots.empty(), "empty table");
    robotUpdate.currentHealth = 90;
    require(robotStateStore.applyDynamicUpdate(robotUpdate), "first value");
    const auto firstSnapshot = stateReader.snapshot();
    robotUpdate.sourceInfo.receivedAt = startTime + Milliseconds{4000};
    require(robotStateStore.applyDynamicUpdate(robotUpdate), "same value refresh");
    require(!robotStateStore.expireFields(expiryPolicy, startTime + Milliseconds{5000}), "early expiry");
    robotUpdate.currentHealth.reset();
    robotUpdate.sourceInfo.receivedAt = startTime + Milliseconds{8000};
    require(!robotStateStore.applyDynamicUpdate(robotUpdate), "absent must not refresh");
    require(robotStateStore.expireFields(expiryPolicy, startTime + Milliseconds{9000}), "late expiry");
    require(!robotStateStore.expireFields(expiryPolicy, startTime + Milliseconds{10000}), "duplicate expiry");
    auto robotSnapshot = robotStateStore.snapshotFor({3});
    require(robotSnapshot.currentHealth.value == 90 &&
            robotSnapshot.currentHealth.sourceAndValidity.freshness == DataFreshness::Stale, "preserve stale");
    robotUpdate.currentHealth = 0;
    robotUpdate.sourceInfo.sessionGeneration = 1;
    require(!robotStateStore.applyDynamicUpdate(robotUpdate), "old session");
    robotUpdate.sourceInfo.sessionGeneration = 3;
    robotUpdate.sourceInfo.receivedAt = startTime + Milliseconds{11000};
    require(robotStateStore.applyDynamicUpdate(robotUpdate), "explicit zero");
    require(robotStateStore.snapshotFor({3}).currentHealth.value == 0, "stored zero");
    require(!robotStateStore.snapshotFor({4}).currentHealth.value, "other robot");
    require(firstSnapshot.robotSnapshots.front().currentHealth.value == 90, "snapshot changed");
    // 同一台机器人先收到全包，随后只有血量获得刷新。
    robotUpdate.robotId = RobotId{4};
    robotUpdate.currentHealth = 90;
    robotUpdate.currentHeat = 12.5;
    robotUpdate.lastProjectileFireRate = 18.25;
    robotUpdate.reserved = 7;
    robotUpdate.currentBufferEnergy = 50;
    robotUpdate.currentExperience = 120;
    robotUpdate.experienceForUpgrade = 80;
    robotUpdate.totalProjectilesFired = 25;
    robotUpdate.remainingAmmo = 75;
    robotUpdate.isOutOfCombat = true;
    robotUpdate.outOfCombatCountdown = 0;
    robotUpdate.canRemoteHeal = false;
    robotUpdate.canRemoteAmmo = true;
    require(robotStateStore.applyDynamicUpdate(robotUpdate), "full packet");
    RobotDynamicUpdate healthOnly;
    healthOnly.robotId = RobotId{4};
    healthOnly.sourceInfo = robotUpdate.sourceInfo;
    healthOnly.sourceInfo.receivedAt = startTime + Milliseconds{14000};
    healthOnly.currentHealth = 90;
    require(robotStateStore.applyDynamicUpdate(healthOnly), "partial refresh");
    robotStateStore.expireFields(expiryPolicy, startTime + Milliseconds{16000});
    const auto mixed = robotStateStore.snapshotFor({4});
    auto checkStale = [](const auto& field, auto expected) {
        require(field.value == expected && field.sourceAndValidity.freshness == DataFreshness::Stale,
                "missing field overwritten or incorrectly refreshed");
    };
    require(mixed.currentHealth.sourceAndValidity.freshness == DataFreshness::Fresh, "fresh health");
    checkStale(mixed.currentHeat, 12.5);
    checkStale(mixed.lastProjectileFireRate, 18.25);
    checkStale(mixed.reserved, 7);
    checkStale(mixed.currentBufferEnergy, 50);
    checkStale(mixed.currentExperience, 120);
    checkStale(mixed.experienceForUpgrade, 80);
    checkStale(mixed.totalProjectilesFired, 25);
    checkStale(mixed.remainingAmmo, 75);
    checkStale(mixed.isOutOfCombat, true);
    checkStale(mixed.outOfCombatCountdown, 0);
    checkStale(mixed.canRemoteHeal, false);
    checkStale(mixed.canRemoteAmmo, true);
    require(robotStateStore.snapshotFor({3}).currentHealth.value == 0, "independent robot");
    robotUpdate.sourceInfo.receivedAt = startTime + Milliseconds{17000};
    robotUpdate.canRemoteAmmo = false;
    robotUpdate.currentHeat = 0.0f;
    require(robotStateStore.applyDynamicUpdate(robotUpdate), "restore");
    const auto restored = robotStateStore.snapshotFor({4});
    require(restored.canRemoteAmmo.value == false && restored.currentHeat.value == 0.0f
        && restored.currentHeat.sourceAndValidity.freshness == DataFreshness::Fresh, "restore zero and false");

    int notifications = 0;
    SubscriptionId subscriptionId = stateReader.subscribe([&](const StateSnapshot& state) {
        ++notifications;
        require(state.stateRevision == 1, "revision");
        stateReader.unsubscribe(subscriptionId);
    });
    stateReader.notifyStateChanged();
    stateReader.notifyStateChanged();
    require(notifications == 1, "unsubscribe");
}
