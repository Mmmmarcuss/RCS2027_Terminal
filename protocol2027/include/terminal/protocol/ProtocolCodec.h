// 用途：验证正式与模拟下行消息，编码九类上行指令。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/interfaces/IOfficialProtocolCodec.h"

namespace terminal::protocol {
class ProtocolCodec final : public IOfficialProtocolCodec {
    MapCalibration mapCalibration_;
public:
    void setMapCalibration(const MapCalibration& calibration) { mapCalibration_=calibration; }
    OperationResult<DecodedMessageContents> decode(const ReceivedMqttMessage& message) const override;
    OperationResult<EncodedMqttCommand> encode(const CommandIntent& command) const override;
};
}
