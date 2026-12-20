/**
 * 文件用途：规定重装机器人机械臂返回的实测状态如何保存。
 * 举个例子：例如实测关节角度、末端位置、夹爪是否闭合，以及车端确认的控制状态。
 * 谁来使用：重装状态模块保存这些反馈，专属页面用它显示实车当前情况。
 * 开发时注意：它与DeviceInputTypes的控制器输入分开；目前未包含完整官方科技核心状态，也不实现控制或运动学。
 */
#pragma once

#include "FieldValidityTypes.h"
#include "GeometryTypes.h"
#include <optional>
#include <vector>

namespace terminal {
enum class ArmControlState { NoDevice, Disabled, AwaitingConfirmation, Enabled, Paused, Fault };
struct ArmFeedbackUpdate {
    RobotId robotId;
    DataSourceInfo sourceInfo;
    std::optional<std::vector<JointMeasurement>> measuredJoints;
    std::optional<CartesianPosition> measuredEndPosition;
    std::optional<CoordinateFrame> coordinateFrame;
    std::optional<bool> isGripperClosed;
    std::optional<ArmControlState> confirmedControlState;
    std::optional<RequestId> acknowledgedRequestId;
};
struct ArmFeedbackSnapshot {
    RobotId robotId;
    FieldState<std::vector<JointMeasurement>> measuredJoints;
    FieldState<CartesianPosition> measuredEndPosition;
    FieldState<CoordinateFrame> coordinateFrame;
    FieldState<bool> isGripperClosed;
    FieldState<ArmControlState> confirmedControlState;
};
}
