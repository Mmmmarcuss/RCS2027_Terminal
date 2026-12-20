/**
 * 文件用途：规定怎样描述一次值得提醒、记录或播报的事情。
 * 举个例子：例如一条判罚通知、一次连接断开，包含事件编号、说明、严重程度和有效期。
 * 谁来使用：提示框、语音和日志可以处理同一条TerminalEvent，不用各自重新解释原始消息。
 * 开发时注意：这里只有事件的数据格式；判断事件、过滤重复和显示弹窗在其他模块实现。
 */
#pragma once

#include "FieldValidityTypes.h"
#include <optional>
#include <string>

namespace terminal {
enum class EventSeverity { Info, Warning, Error, Critical };
enum class TerminalEventType { Unknown, OfficialEvent, Penalty, DataFreshnessChanged, LinkChanged, CommandChanged };
struct TerminalEvent {
    EventId eventId;
    TerminalEventType eventType = TerminalEventType::Unknown;
    EventSeverity severity = EventSeverity::Info;
    DataSourceInfo sourceInfo;
    std::optional<std::uint32_t> officialEventCode;
    std::string deduplicationKey;
    std::string description;
    std::optional<MonotonicTimePoint> expiresAt;
};
}
