/**
 * 文件用途：规定机器人、电脑终端、外设、视频和一次操作分别使用什么编号。
 * 举个例子：例如RobotId表示机器人编号，RequestId区分两次不同的补弹请求。
 * 谁来使用：通信、状态、页面等模块共同使用，避免各自把同一个编号定义成不同类型。
 * 开发时注意：这里只定义编号和运行模式，不会自动寻找设备或检查官方编号是否合法。
 */
#pragma once

#include <cstdint>
#include <string>

namespace terminal {
inline constexpr std::uint32_t ContractVersion = 1;
struct RobotId { std::uint32_t value = 0; };
inline bool operator==(RobotId leftRobotId, RobotId rightRobotId) noexcept { return leftRobotId.value == rightRobotId.value; }
inline bool operator!=(RobotId leftRobotId, RobotId rightRobotId) noexcept { return !(leftRobotId == rightRobotId); }
struct TerminalId { std::string value; };
struct DeviceId { std::string value; };
struct VideoStreamId { std::string value; };
struct RequestId { std::string value; };
struct EventId { std::string value; };
using SessionGeneration = std::uint64_t;
using SequenceNumber = std::uint64_t;
using StateRevision = std::uint64_t;
using SubscriptionId = std::uint64_t;
enum class RunMode { Simulation, Competition, Replay };
enum class UserRole { Operator, Commander };
struct SessionInfo {
    TerminalId terminalId;
    RobotId boundRobotId;
    SessionGeneration sessionGeneration = 0;
    RunMode runMode = RunMode::Simulation;
};
}
