/**
 * 文件用途：给数据附上来历、收到时间和是否过期的信息。
 * 举个例子：例如保存血量90时，同时记录来自哪台机器人、哪次连接、何时收到。
 * 谁来使用：FieldState把一个数值和这些说明放在一起，区分未收到、正常和过期。
 * 开发时注意：这里只定义记录格式；具体多久算超时由状态模块决定，不在这里启动计时器。
 */
#pragma once

#include "IdentityTypes.h"
#include "OperationResult.h"
#include <chrono>
#include <optional>
#include <string>

namespace terminal {
using MonotonicTimePoint = std::chrono::steady_clock::time_point;
using Milliseconds = std::chrono::milliseconds;
enum class DataSourceKind { Unknown, Official, RobotCustom, TeamTerminal, Simulator, Replay };
enum class DataFreshness { Unknown, Fresh, Degraded, Stale, Expired };
struct DataSourceInfo {
    DataSourceKind sourceKind = DataSourceKind::Unknown;
    TerminalId sourceTerminalId;
    std::optional<RobotId> sourceRobotId;
    SessionGeneration sessionGeneration = 0;
    std::optional<SequenceNumber> sequenceNumber;
    std::string clockDomainId;
    std::optional<MonotonicTimePoint> receivedAt;
    std::optional<std::int64_t> sourceUtcMilliseconds;
};
struct FieldSourceAndValidity {
    DataFreshness freshness = DataFreshness::Unknown;
    DataSourceInfo sourceInfo;
    std::optional<MonotonicTimePoint> lastValidReceivedAt;
    std::optional<Error> lastError;
};
template<class T> struct FieldState {
    std::optional<T> value;
    FieldSourceAndValidity sourceAndValidity;
};
}
