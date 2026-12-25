// 用途：管理MQTT 订阅、连接代次和断线重试。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/interfaces/IMqttTransport.h"
#include "terminal/MapTypes.h"
#include <QMqttClient>
#include <QTimer>
#include <memory>
#include <map>

namespace terminal::transport {
class MqttTransport final : public IMqttTransport {
public:
    MqttTransport();
    void setMapRole(MapRole role) { mapRole_=role; }
    ~MqttTransport() override;
    void setCallbacks(MqttCallbacks callbacks) override;
    OperationStatus start(const MqttEndpoint& endpoint) override;
    void stop() override;
    OperationStatus subscribe(const std::vector<std::string>& topics) override;
    OperationStatus publish(const MqttPublishRequest& request) override;
private:
    void connectToBroker();
    void subscribeToTopic(const std::string& topic);
    void retryConnection();
    void reportStatus(ConnectionState state);
    MapRole mapRole_=MapRole::Observer;
    MqttEndpoint endpoint_;
    MqttCallbacks callbacks_;
    std::vector<std::string> topics_;
    std::unique_ptr<QMqttClient> mqttClient_;
    QTimer reconnectTimer_;
    std::size_t confirmedTopics_ = 0;
    int retryStep_ = 0;
    SessionGeneration sessionGeneration_ = 0;
    void cancelPending();
    std::map<qint32, RequestId> pending_;
    std::map<std::string, MonotonicTimePoint> nextAllowed_;
    bool isRunning_ = false;
};
}
