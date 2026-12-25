/**
 * 文件用途：规定解析出的新状态，以及程序已经保存的当前状态，分别长什么样。
 * 举个例子：例如RobotDynamicUpdate表示这次收到的血量等字段；RobotDynamicSnapshot表示已保存的值及有效状态。
 * 谁来使用：协议模块交出Update，状态模块处理后向展示模块提供Snapshot。
 * 开发时注意：没有提供的字段保持空，不填成0；当前13个机器人动态字段完整，其他状态以后继续扩展。
 */
#pragma once

#include "FieldValidityTypes.h"
#include "GeometryTypes.h"
#include "MapTypes.h"
#include "ArmFeedbackTypes.h"
#include <optional>
#include <variant>
#include <vector>

namespace terminal {
struct RobotDynamicUpdate {
    RobotId robotId;
    DataSourceInfo sourceInfo;
    std::optional<std::uint32_t> currentHealth;
    std::optional<float> currentHeat;
    std::optional<float> lastProjectileFireRate;
    std::optional<std::uint32_t> reserved;
    std::optional<std::uint32_t> currentBufferEnergy;
    std::optional<std::uint32_t> currentExperience;
    std::optional<std::uint32_t> experienceForUpgrade;
    std::optional<std::uint32_t> totalProjectilesFired;
    std::optional<std::uint32_t> remainingAmmo;
    std::optional<bool> isOutOfCombat;
    std::optional<std::uint32_t> outOfCombatCountdown;
    std::optional<bool> canRemoteHeal;
    std::optional<bool> canRemoteAmmo;
};
struct RobotDynamicSnapshot {
    RobotId robotId;
    FieldState<std::uint32_t> currentHealth;
    FieldState<float> currentHeat;
    FieldState<float> lastProjectileFireRate;
    FieldState<std::uint32_t> reserved;
    FieldState<std::uint32_t> currentBufferEnergy;
    FieldState<std::uint32_t> currentExperience;
    FieldState<std::uint32_t> experienceForUpgrade;
    FieldState<std::uint32_t> totalProjectilesFired;
    FieldState<std::uint32_t> remainingAmmo;
    FieldState<bool> isOutOfCombat;
    FieldState<std::uint32_t> outOfCombatCountdown;
    FieldState<bool> canRemoteHeal;
    FieldState<bool> canRemoteAmmo;
};
struct MatchUpdate {
    DataSourceInfo sourceInfo;
    std::optional<std::uint32_t> currentRound;
    std::optional<std::uint32_t> totalRounds;
    std::optional<std::uint32_t> redScore;
    std::optional<std::uint32_t> blueScore;
    std::optional<std::uint32_t> stageCode;
    std::optional<std::int32_t> remainingSeconds;
    std::optional<std::int32_t> elapsedSeconds;
    std::optional<bool> isPaused;
    std::optional<std::uint32_t> gameResult;
    std::optional<std::uint32_t> endReason;
};
struct MatchSnapshot {
    FieldState<std::uint32_t> currentRound;
    FieldState<std::uint32_t> totalRounds;
    FieldState<std::uint32_t> redScore;
    FieldState<std::uint32_t> blueScore;
    FieldState<std::uint32_t> stageCode;
    FieldState<std::int32_t> remainingSeconds;
    FieldState<std::int32_t> elapsedSeconds;
    FieldState<bool> isPaused;
    FieldState<std::uint32_t> gameResult;
    FieldState<std::uint32_t> endReason;
};
struct RobotPositionUpdate {
    RobotId robotId;
    DataSourceInfo sourceInfo;
    CoordinateFrame coordinateFrame;
    std::optional<CartesianPosition> position;
    std::optional<double> yawRadians;
};
struct RobotPositionSnapshot {
    RobotId robotId;
    CoordinateFrame coordinateFrame;
    FieldState<CartesianPosition> position;
    FieldState<double> yawRadians;
};
using StateUpdate = std::variant<MatchUpdate, RobotDynamicUpdate, RobotPositionUpdate, ArmFeedbackUpdate, MapUpdate>;
struct StateSnapshot {
    StateRevision stateRevision = 0;
    MatchSnapshot matchSnapshot;
    std::vector<RobotDynamicSnapshot> robotSnapshots;
    std::vector<RobotPositionSnapshot> robotPositions;
    std::vector<ArmFeedbackSnapshot> armFeedbackSnapshots;
    MapSnapshot map;
};
}
