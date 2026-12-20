/**
 * 文件用途：规定MQTT通信类必须提供哪些函数，供其他模块连接、订阅和发布消息。
 * 举个例子：调用start、subscribe、publish、stop；收到消息或连接变化时，通过已登记的回调通知使用者。
 * 谁来使用：MqttTransport 实现本机接收，AppBootstrap 将原始消息交给协议模块。
 * 开发时注意：接口本身不会连接服务器；函数成功返回只表示本地接收了请求，连接和投递结果要看后续通知。
 */
#pragma once
#include "../MqttTransportTypes.h"
#include <functional>
#include <vector>

namespace terminal {
struct MqttCallbacks {
    std::function<void(const ReceivedMqttMessage&)> messageReceived;
    std::function<void(const MqttLinkStatus&)> statusChanged;
    std::function<void(const MqttDeliveryUpdate&)> deliveryUpdated;
};
class IMqttTransport {
public:
    virtual ~IMqttTransport() = default;
    virtual void setCallbacks(MqttCallbacks callbacks) = 0;
    virtual OperationStatus start(const MqttEndpoint& endpoint) = 0;
    virtual void stop() = 0;
    virtual OperationStatus subscribe(const std::vector<std::string>& topics) = 0;
    virtual OperationStatus publish(const MqttPublishRequest& request) = 0;
};
}
