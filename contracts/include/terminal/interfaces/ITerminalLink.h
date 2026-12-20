/**
 * 文件用途：规定两台队内终端之间的连接如何启动、发送、接收和停止。
 * 举个例子：同步服务调用send发送共享消息，对方消息到达后通过messageReceived通知。
 * 谁来使用：以后可以由TCP适配器实现，模块使用方不直接操作底层Socket。
 * 开发时注意：它只交付共享消息，不直接改本地状态，也不自动获得操作其他机器人的权限。
 */
#pragma once
#include "../TerminalSyncTypes.h"
#include "../MqttTransportTypes.h"
#include <functional>

namespace terminal {
struct TerminalLinkCallbacks {
    std::function<void(const ReceivedSyncMessage&)> messageReceived;
    std::function<void(ConnectionState)> stateChanged;
    std::function<void(const Error&)> errorOccurred;
};
class ITerminalLink {
public:
    virtual ~ITerminalLink() = default;
    virtual OperationStatus start(const TerminalLinkEndpoint& endpoint) = 0;
    virtual void stop() = 0;
    virtual OperationStatus send(const TerminalSyncMessage& message) = 0;
    virtual void setCallbacks(TerminalLinkCallbacks callbacks) = 0;
};
}
