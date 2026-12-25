// 用途：管理MQTT 订阅、连接代次和断线重试。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/transport/MqttTransport.h"
#include <QMqttMessage>
#include <QMqttSubscription>
#include <QMqttTopicFilter>
#include <algorithm>
#include "terminal/protocol/MqttTopicRegistry.h"

namespace terminal::transport {
MqttTransport::MqttTransport() {
    reconnectTimer_.setSingleShot(true);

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
    const auto& session = endpoint.session;
    const bool local = session.runMode == RunMode::Simulation && endpoint.host == "127.0.0.1";
    const bool official = session.runMode == RunMode::Competition && endpoint.host == "192.168.12.1"
        && endpoint.port == 3333 && endpoint.clientId == std::to_string(session.boundRobotId.value);
    if (isRunning_ || (!local && !official) || !endpoint.port || endpoint.clientId.empty() || !session.boundRobotId.value)
        return OperationStatus::failure({OperationErrorCode::InvalidArgument, "Invalid MQTT endpoint"});
    endpoint_ = endpoint;
    isRunning_ = true;
    connectToBroker();
    return successfulOperation();
}

void MqttTransport::stop() {
    if (!isRunning_) return;
    isRunning_ = false;
    reconnectTimer_.stop();
    cancelPending();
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
    constexpr int delays[]{100,200,500,1000};
    reconnectTimer_.start(delays[retryStep_]);
    retryStep_=std::min(3,retryStep_+1);
    cancelPending();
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
    QObject::connect(client, &QMqttClient::messageSent, client, [this](qint32 id) {
        const auto entry = pending_.extract(id);
        if (!entry.empty() && callbacks_.deliveryUpdated)
            callbacks_.deliveryUpdated({entry.mapped(), sessionGeneration_, MqttDeliveryStage::BrokerAcknowledged,
                                        std::chrono::steady_clock::now(), {}});
    });
    QObject::connect(client, &QMqttClient::connected, client, [this] {
        if (reconnectTimer_.isActive()) return;
        confirmedTopics_=0;
        if (!topics_.empty()) reportStatus(ConnectionState::Subscribing);
        for (const auto& topic : topics_) subscribeToTopic(topic);
        if (topics_.empty() && !reconnectTimer_.isActive()) reportStatus(ConnectionState::Connected);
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
    auto* subscription = mqttClient_->subscribe(QMqttTopicFilter(QString::fromStdString(topic)), 1);
    if (!subscription) {
        retryConnection();
        return;
    }
    QObject::connect(subscription, &QMqttSubscription::stateChanged, mqttClient_.get(),
                     [this](QMqttSubscription::SubscriptionState state) {
        if (!isRunning_ || reconnectTimer_.isActive()) return;
        if (state == QMqttSubscription::Error) retryConnection();
        if (state == QMqttSubscription::Subscribed && ++confirmedTopics_==topics_.size()) {
            retryStep_=0;
            reportStatus(ConnectionState::Connected);
        }
    });
    QObject::connect(subscription, &QMqttSubscription::messageReceived, mqttClient_.get(),
                     [this](const QMqttMessage& packet) {
        if (!callbacks_.messageReceived || !isRunning_ || reconnectTimer_.isActive()) return;
        ReceivedMqttMessage message;
        message.topic = packet.topic().name().toStdString();
        const auto bytes = packet.payload();
        message.payload.assign(bytes.begin(), bytes.end());
        message.isRetained = packet.retain();
        message.session = endpoint_.session;
        message.sourceInfo.sourceKind = message.session.runMode == RunMode::Simulation
            ? DataSourceKind::Simulator : DataSourceKind::Official;
        message.sourceInfo.sourceRobotId = message.session.boundRobotId;
        message.sourceInfo.sessionGeneration = sessionGeneration_;
        message.sourceInfo.receivedAt = std::chrono::steady_clock::now();
        callbacks_.messageReceived(message);
    });
}

void MqttTransport::cancelPending() {
    const auto pending = std::move(pending_);
    pending_.clear();
    for (const auto& [id, request] : pending)
        if (callbacks_.deliveryUpdated)
            callbacks_.deliveryUpdated({request, sessionGeneration_, MqttDeliveryStage::Cancelled,
                                        std::chrono::steady_clock::now(), {}});
}

OperationStatus MqttTransport::publish(const MqttPublishRequest& request) {
    using Registry = protocol::MqttTopicRegistry;
    using namespace std::chrono;
    const auto now = steady_clock::now();
    if (!isRunning_ || reconnectTimer_.isActive() || !mqttClient_ || mqttClient_->state() != QMqttClient::Connected)
        return OperationStatus::failure({OperationErrorCode::NotConnected, "MQTT disconnected"});
    if (confirmedTopics_!=topics_.size())
        return OperationStatus::failure({OperationErrorCode::NotConnected,"Subscriptions pending"});
    if (request.sessionGeneration != sessionGeneration_)
        return OperationStatus::failure({OperationErrorCode::WrongSession, "Session changed"});
    if (request.deadline && now >= *request.deadline)
        return OperationStatus::failure({OperationErrorCode::Timeout, "Expired command"});
    const bool simulation = endpoint_.session.runMode == RunMode::Simulation;
    const auto& names = Registry::outgoing();
    const auto it = std::find_if(names.begin(), names.end(), [&](const auto& name) {
        return request.topic == Registry::wireTopic(name, simulation);
    });
    const auto qos = static_cast<quint8>(request.qos);
    if (it == names.end() || request.retainMessage || qos > 1 || request.requestId.value.empty() || request.payload.empty())
        return OperationStatus::failure({OperationErrorCode::InvalidArgument, "Invalid publish request"});
    if (qos && pending_.size() >= 128)
        return OperationStatus::failure({OperationErrorCode::QueueFull, "Too many pending commands"});
    auto& next = nextAllowed_[*it];
    if (next > now)
        return OperationStatus::failure({OperationErrorCode::RateLimited, "发送过快，请稍后重试"});
    const QByteArray data(reinterpret_cast<const char*>(request.payload.data()), request.payload.size());
    const auto id = mqttClient_->publish(QMqttTopicName(QString::fromStdString(request.topic)), data, qos, false);
    if (id < 0) return OperationStatus::failure({OperationErrorCode::IoError, "MQTT publish failed"});
    // 标记按角色限频，调试面板与地图共用时间戳。流式数据不排队补发。
    const bool stream = *it == "KeyboardMouseControl" || *it == "CustomControl";
    const auto markInterval = mapRole_==MapRole::Gunner ? 500 : 3000;
    next = now + (stream ? nanoseconds(13333334) : milliseconds(*it == "MapClickCmd" ? markInterval : 100));
    if (qos) pending_[id] = request.requestId;
    if (callbacks_.deliveryUpdated)
        callbacks_.deliveryUpdated({request.requestId, sessionGeneration_, MqttDeliveryStage::Submitted, now, {}});
    return successfulOperation();
}
}
