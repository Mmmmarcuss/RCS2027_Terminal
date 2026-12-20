// 用途：管理本机 MQTT 订阅、连接代次和断线重试。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/transport/MqttTransport.h"
#include <QMqttMessage>
#include <QMqttSubscription>
#include <QMqttTopicFilter>
#include <algorithm>

namespace terminal::transport {
MqttTransport::MqttTransport() {
    reconnectTimer_.setSingleShot(true);
    reconnectTimer_.setInterval(2000);
    QObject::connect(&reconnectTimer_, &QTimer::timeout, &reconnectTimer_, [this] { connectToBroker(); });
}

MqttTransport::~MqttTransport() {
    setCallbacks({});
    stop();
}

void MqttTransport::setCallbacks(MqttCallbacks callbacks) {
    callbacks_ = std::move(callbacks);
}

OperationStatus MqttTransport::start(const MqttEndpoint& endpoint) {
    if (isRunning_ || endpoint.host != "127.0.0.1" || !endpoint.port || endpoint.clientId.empty()
        || endpoint.session.runMode != RunMode::Simulation || !endpoint.session.boundRobotId.value)
        return OperationStatus::failure({OperationErrorCode::InvalidArgument, "Expected local simulation endpoint"});
    endpoint_ = endpoint;
    isRunning_ = true;
    connectToBroker();
    return successfulOperation();
}

void MqttTransport::stop() {
    if (!isRunning_) return;
    isRunning_ = false;
    reconnectTimer_.stop();
    mqttClient_.reset();
    topics_.clear();
    reportStatus(ConnectionState::Disconnected);
}

void MqttTransport::reportStatus(ConnectionState state) {
    MqttLinkStatus linkStatus;
    linkStatus.state = state;
    linkStatus.sessionGeneration = sessionGeneration_;
    if (state == ConnectionState::Fault)
        linkStatus.lastError = Error{OperationErrorCode::NotConnected, "MQTT connection or subscription failed", true};
    if (callbacks_.statusChanged) callbacks_.statusChanged(linkStatus);
}

void MqttTransport::retryConnection() {
    if (!isRunning_ || reconnectTimer_.isActive()) return;
    reconnectTimer_.start();
    reportStatus(ConnectionState::Fault);
}

void MqttTransport::connectToBroker() {
    if (!isRunning_) return;
    // 每次尝试使用新客户端，旧订阅和信号连接随旧对象一起释放。
    mqttClient_ = std::make_unique<QMqttClient>();
    endpoint_.session.sessionGeneration = ++sessionGeneration_;
    auto* client = mqttClient_.get();
    client->setHostname(QString::fromStdString(endpoint_.host));
    client->setPort(endpoint_.port);
    client->setClientId(QString::fromStdString(endpoint_.clientId));
    client->setProtocolVersion(QMqttClient::MQTT_3_1_1);
    client->setCleanSession(true);
    QObject::connect(client, &QMqttClient::connected, client, [this] {
        if (reconnectTimer_.isActive()) return;
        for (const auto& topic : topics_) subscribeToTopic(topic);
        if (!reconnectTimer_.isActive()) reportStatus(ConnectionState::Connected);
    });
    QObject::connect(client, &QMqttClient::disconnected, client, [this] { retryConnection(); });
    QObject::connect(client, &QMqttClient::errorChanged, client, [this](QMqttClient::ClientError error) {
        if (error != QMqttClient::NoError) retryConnection();
    });
    reportStatus(ConnectionState::Connecting);
    client->connectToHost();
}

OperationStatus MqttTransport::subscribe(const std::vector<std::string>& topics) {
    for (const auto& topic : topics) {
        if (!QMqttTopicName(QString::fromStdString(topic)).isValid())
            return OperationStatus::failure({OperationErrorCode::InvalidArgument, "Expected exact topic name"});
    }
    for (const auto& topic : topics) {
        if (std::find(topics_.begin(), topics_.end(), topic) != topics_.end()) continue;
        topics_.push_back(topic);
        if (mqttClient_ && mqttClient_->state() == QMqttClient::Connected) subscribeToTopic(topic);
    }
    return successfulOperation();
}

void MqttTransport::subscribeToTopic(const std::string& topic) {
    auto* subscription = mqttClient_->subscribe(QMqttTopicFilter(QString::fromStdString(topic)), 0);
    if (!subscription) {
        retryConnection();
        return;
    }
    QObject::connect(subscription, &QMqttSubscription::stateChanged, mqttClient_.get(),
                     [this](QMqttSubscription::SubscriptionState state) {
        if (state == QMqttSubscription::Error) retryConnection();
    });
    QObject::connect(subscription, &QMqttSubscription::messageReceived, mqttClient_.get(),
                     [this](const QMqttMessage& packet) {
        if (!callbacks_.messageReceived || !isRunning_ || reconnectTimer_.isActive()) return;
        ReceivedMqttMessage message;
        message.topic = packet.topic().name().toStdString();
        message.payload.assign(packet.payload().begin(), packet.payload().end());
        message.isRetained = packet.retain();
        message.session = endpoint_.session;
        message.sourceInfo.sourceKind = DataSourceKind::Simulator;
        message.sourceInfo.sourceRobotId = message.session.boundRobotId;
        message.sourceInfo.sessionGeneration = sessionGeneration_;
        message.sourceInfo.receivedAt = std::chrono::steady_clock::now();
        callbacks_.messageReceived(message);
    });
}

OperationStatus MqttTransport::publish(const MqttPublishRequest&) {
    return OperationStatus::failure({OperationErrorCode::Unsupported, "Client is receive-only"});
}
}
