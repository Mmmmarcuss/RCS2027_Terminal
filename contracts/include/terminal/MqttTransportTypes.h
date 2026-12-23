/**
 * 文件用途：规定MQTT模块收发时需要装在一起的信息。
 * 举个例子：例如ReceivedMqttMessage保存收到的Topic和原始字节；MqttPublishRequest保存准备发布的Topic和字节。
 * 谁来使用：还定义服务器连接参数、连接状态，以及消息是否排队、提交或得到Broker确认。
 * 开发时注意：这里不理解血量等具体字段；收到的原始字节要交给协议模块解析。
 */
#pragma once

#include "FieldValidityTypes.h"
#include <optional>
#include <string>
#include <vector>

namespace terminal {
using ByteBuffer = std::vector<std::uint8_t>;
enum class ConnectionState { Disconnected, Connecting, Connected, Fault, Subscribing };
enum class MqttQos : std::uint8_t { AtMostOnce = 0, AtLeastOnce = 1 };
struct MqttEndpoint {
    std::string host;
    std::uint16_t port = 0;
    std::string clientId;
    SessionInfo session;
};
struct ReceivedMqttMessage {
    std::string topic;
    ByteBuffer payload;
    SessionInfo session;
    DataSourceInfo sourceInfo;
    bool isRetained = false;
};
struct MqttPublishRequest {
    RequestId requestId;
    SessionGeneration sessionGeneration = 0;
    std::string topic;
    ByteBuffer payload;
    MqttQos qos = MqttQos::AtLeastOnce;
    bool retainMessage = false;
    std::optional<MonotonicTimePoint> deadline;
};
enum class MqttDeliveryStage { Queued, Submitted, BrokerAcknowledged, Failed, Cancelled };
struct MqttDeliveryUpdate {
    RequestId requestId;
    SessionGeneration sessionGeneration = 0;
    MqttDeliveryStage stage = MqttDeliveryStage::Queued;
    MonotonicTimePoint observedAt{};
    std::optional<Error> error;
};
struct MqttLinkStatus {
    ConnectionState state = ConnectionState::Disconnected;
    SessionGeneration sessionGeneration = 0;
    std::optional<MonotonicTimePoint> lastMessageAt;
    std::optional<Error> lastError;
};
}
