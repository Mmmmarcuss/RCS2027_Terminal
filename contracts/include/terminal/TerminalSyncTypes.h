/**
 * 文件用途：规定队内一台终端向另一台终端共享信息时，需要附带哪些说明。
 * 举个例子：例如发送方编号、哪次连接、消息序号，以及共享的状态、更新或事件。
 * 谁来使用：多终端同步模块用它区分来源、过滤重复并组织共享内容。
 * 开发时注意：这是程序内部格式；网络上的具体编码尚未确定，本机计时时间不能直接拿去与另一台电脑比较。
 */
#pragma once

#include "StateTypes.h"
#include "EventTypes.h"
#include <optional>
#include <variant>

namespace terminal {
struct TerminalHeartbeat { TerminalId terminalId; UserRole role = UserRole::Operator; };
using TerminalSyncPayload = std::variant<std::monostate, TerminalHeartbeat, StateSnapshot, StateUpdate, TerminalEvent>;
struct TerminalSyncMessage {
    std::uint32_t contractVersion = ContractVersion;
    TerminalId sourceTerminalId;
    SessionGeneration sourceSessionGeneration = 0;
    SequenceNumber sequenceNumber = 0;
    std::uint32_t hopCount = 0;
    std::optional<Milliseconds> ageAtSend;
    TerminalSyncPayload payload;
};
struct ReceivedSyncMessage {
    TerminalSyncMessage envelope;
    MonotonicTimePoint receivedAt{};
};
struct TerminalLinkEndpoint { std::string host; std::uint16_t port = 0; TerminalId localTerminalId; };
}
