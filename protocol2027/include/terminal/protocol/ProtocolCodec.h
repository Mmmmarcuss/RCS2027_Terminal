// 用途：检查模拟消息身份并解析 RobotDynamicStatus 的 13 个可选字段。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/interfaces/IOfficialProtocolCodec.h"

namespace terminal::protocol {
class ProtocolCodec final : public IOfficialProtocolCodec {
public:
    OperationResult<DecodedMessageContents> decode(const ReceivedMqttMessage& message) const override;
    OperationResult<EncodedMqttCommand> encode(const CommandIntent& command) const override;
};
}
