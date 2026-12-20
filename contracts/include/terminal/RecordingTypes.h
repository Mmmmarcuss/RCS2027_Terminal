/**
 * 文件用途：规定交给日志和记录模块保存的一条内容长什么样。
 * 举个例子：例如记录发生时间、内容类别、严重程度和关联操作编号；RecorderStatus表示积压或写入故障。
 * 谁来使用：业务模块提交RecordEntry，记录模块以后负责写文件或SQLite。
 * 开发时注意：这里不打开文件、不创建数据库；队列满或磁盘故障由记录模块明确报告。
 */
#pragma once

#include "MqttTransportTypes.h"
#include "EventTypes.h"

namespace terminal {
struct RecordEntry {
    std::string category;
    EventSeverity severity = EventSeverity::Info;
    MonotonicTimePoint observedAt{};
    std::optional<RequestId> relatedRequestId;
    ByteBuffer payload;
};
struct RecorderStatus {
    bool isAcceptingRecords = false;
    std::size_t queuedEntryCount = 0;
    std::uint64_t droppedEntryCount = 0;
    std::optional<Error> lastError;
};
}
