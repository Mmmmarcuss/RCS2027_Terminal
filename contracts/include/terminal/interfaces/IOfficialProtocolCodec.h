/**
 * 文件用途：规定官方消息解析器必须提供解码和编码两个入口。
 * 举个例子：decode把收到的Topic与字节转换成状态等结果；encode把操作请求转换成Topic与字节。
 * 谁来使用：通信模块负责送字节，状态与命令模块使用编解码结果。
 * 开发时注意：这是函数接口，ProtocolCodec 当前解析模拟机器人动态状态；这两个调用没有本接口定义的异步回调，也不建立网络连接。
 */
#pragma once
#include "../ProtocolMessageTypes.h"
#include "../CommandTypes.h"

namespace terminal {
class IOfficialProtocolCodec {
public:
    virtual ~IOfficialProtocolCodec() = default;
    virtual OperationResult<DecodedMessageContents> decode(const ReceivedMqttMessage& message) const = 0;
    virtual OperationResult<EncodedMqttCommand> encode(const CommandIntent& command) const = 0;
};
}
