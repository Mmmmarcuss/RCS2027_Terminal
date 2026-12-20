/**
 * 文件用途：规定用户想执行什么操作，以及这次操作目前处理到哪一步。
 * 举个例子：例如请求补弹、地图标记或装配操作；CommandIntent描述请求，CommandOutcome描述结果。
 * 谁来使用：界面或未来控制器提交请求，命令服务检查后再交给协议与通信模块。
 * 开发时注意：这里不发送网络消息；默认空请求不能执行，已发送或Broker确认不能冒充机器人已执行。
 */
#pragma once

#include "FieldValidityTypes.h"
#include "GeometryTypes.h"
#include <array>
#include <optional>
#include <variant>
#include <vector>

namespace terminal {
enum class CommandOrigin { UserInterface, LocalDevice, TeamTerminal };
struct KeyboardMouseIntent {
    std::int32_t mouseX = 0, mouseY = 0, mouseZ = 0;
    bool isLeftButtonDown = false, isRightButtonDown = false, isMiddleButtonDown = false;
    std::uint32_t keyboardMask = 0;
};
struct CustomControlIntent { std::vector<std::uint8_t> data; };
struct MapMarkIntent {
    std::uint32_t sendScope = 0;
    std::array<std::uint8_t, 7> robotIds{};
    std::uint32_t mode = 0, enemyId = 0, ascii = 0, markType = 0;
    float mapX = 0, mapY = 0;
};
struct AssemblyIntent { std::uint32_t operation = 0, difficulty = 0; };
struct PerformanceSelectionIntent { std::uint32_t shooter = 0, chassis = 0, sentryControl = 0; };
struct CommonCommandIntent { std::uint32_t commandType = 0, parameter = 0; };
struct RuneActivateIntent { std::uint32_t activate = 0; };
struct DartIntent { std::uint32_t targetId = 0; bool open = false, launchConfirm = false; };
struct SentryIntent { std::uint32_t commandId = 0; };
struct ArmTargetIntent { std::vector<JointTarget> joints; CoordinateFrame coordinateFrame; };
struct PauseArmIntent {};
struct EnableArmIntent { bool enable = false; };
using CommandPayload = std::variant<std::monostate, KeyboardMouseIntent, CustomControlIntent,
    MapMarkIntent, AssemblyIntent, PerformanceSelectionIntent, CommonCommandIntent,
    RuneActivateIntent, DartIntent, SentryIntent, ArmTargetIntent, PauseArmIntent, EnableArmIntent>;
struct CommandIntent {
    RequestId requestId;
    std::optional<RobotId> targetRobotId;
    CommandOrigin commandOrigin = CommandOrigin::UserInterface;
    UserRole role = UserRole::Operator;
    DataSourceInfo sourceInfo;
    MonotonicTimePoint createdAt{};
    std::optional<MonotonicTimePoint> deadline;
    CommandPayload payload;
};
enum class CommandState {
    Created, Rejected, Queued, SubmittedToTransport, BrokerAcknowledged,
    ExecutionSucceeded, ExecutionFailed, ExecutionUnknown, Cancelled, Expired
};
enum class CommandOutcomeEvidence { LocalDecision, Transport, Broker, OfficialFeedback, RobotFeedback, InferredStateChange };
struct CommandOutcome {
    RequestId requestId;
    CommandState state = CommandState::Created;
    CommandOutcomeEvidence evidence = CommandOutcomeEvidence::LocalDecision;
    MonotonicTimePoint observedAt{};
    std::optional<Error> error;
    std::string description;
};
}
