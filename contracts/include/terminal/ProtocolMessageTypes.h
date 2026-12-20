/**
 * 文件用途：规定协议解析器处理完消息后，交给其他模块什么结果。
 * 举个例子：DecodedMessageContents可以带回状态更新、事件、字段错误或车端自定义数据；EncodedMqttCommand保存编码后的Topic和字节。
 * 谁来使用：它连接原始网络消息与程序内部状态、操作请求。
 * 开发时注意：整个包损坏时报告失败；只有某字段错误时，其余合法字段仍应返回。实际解析代码不在本文件。
 */
#pragma once

#include "StateTypes.h"
#include "EventTypes.h"
#include "MqttTransportTypes.h"
#include <vector>

namespace terminal {
struct FieldDecodeError { std::string fieldName; Error error; };
struct RobotCustomPayload { RobotId robotId; DataSourceInfo sourceInfo; ByteBuffer data; };
struct DecodedMessageContents {
    // 单包字段保留 optional 的缺省语义。原始数据供回放和雷达格式核对。
    std::string messageName;
    std::string fieldsJson;
    ByteBuffer rawPayload;
    std::vector<StateUpdate> stateUpdates;
    std::vector<TerminalEvent> events;
    std::vector<FieldDecodeError> fieldErrors;
    std::optional<RobotCustomPayload> customRobotPayload;
};
struct EncodedMqttCommand {
    std::string topic;
    ByteBuffer payload;
    MqttQos qos = MqttQos::AtLeastOnce;
    bool retainMessage = false;
};
}
