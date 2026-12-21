// 用途：在同一 Qt 事件循环内组装裁判系统收发链路。
// 开发说明：字段解析交给协议模块，状态合并和过期判断交给状态模块。
#include "AppBootstrap.h"
#include "VideoItem.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include <QQmlContext>
#include <QDebug>

namespace terminal::app {
AppBootstrap::~AppBootstrap() {
    videoReceiver_.setCallbacks({});
    videoReceiver_.stop();
    expiryTimer_.stop();
    mqttTransport_.setCallbacks({});
    mqttTransport_.stop();
    stateReader_.unsubscribe(subscriptionId_);
}

bool AppBootstrap::start(const AppConfig& config, const QString& videoPath) {
    const auto robotId = config.mqttEndpoint.session.boundRobotId;
    subscriptionId_ = stateReader_.subscribe([this, robotId](const StateSnapshot& currentState) {
        for (const auto& robotSnapshot : currentState.robotSnapshots) {
            if (robotSnapshot.robotId == robotId) {
                robotViewModel_.updateFromSnapshot(robotSnapshot);
                break;
            }
        }
    });

    const bool simulation = config.mqttEndpoint.session.runMode == RunMode::Simulation;
    messagePanel_.submit = [this, simulation](const CommandIntent& command) {
        const auto encoded = protocolCodec_.encode(command);
        if (!encoded.ok()) return OperationStatus::failure(encoded.error());
        const auto& packet = encoded.value();
        return mqttTransport_.publish({command.requestId, command.sourceInfo.sessionGeneration,
            protocol::MqttTopicRegistry::wireTopic(packet.topic, simulation), packet.payload,
            packet.qos, false, command.deadline});
    };
    static const int videoItemType = qmlRegisterType<VideoItem>("Terminal.Video", 1, 0, "VideoItem");
    Q_UNUSED(videoItemType);
    auto* context = qmlEngine_.rootContext();
    context->setContextProperty("videoEnabled", !videoPath.isEmpty());
    context->setContextProperty("videoPresenter", &videoPresenter_);
    context->setContextProperty("messagePanel", &messagePanel_);
    context->setContextProperty("competitionMode", !simulation && config.networkEnabled);
    context->setContextProperty("robotViewModel", &robotViewModel_);
    context->setContextProperty("linkStatusViewModel", &linkStatusViewModel_);
    context->setContextProperty("boundRobotId", robotId.value);
    context->setContextProperty("simulationEnabled", config.networkEnabled);
    qmlEngine_.load(QUrl(QStringLiteral("qrc:/ui/App.qml")));
    if (qmlEngine_.rootObjects().isEmpty()) return false;
    if (!videoPath.isEmpty()) videoReceiver_.startFile(videoPath.toStdString());
    if (!config.networkEnabled) return true;

    const state_management::DataExpiryPolicy policy(config.robotFieldTimeout);
    QObject::connect(&expiryTimer_, &QTimer::timeout, &expiryTimer_, [this, policy] {
        if (robotStateStore_.expireFields(policy, std::chrono::steady_clock::now()))
            stateReader_.notifyStateChanged();
    });
    expiryTimer_.start(100);

    MqttCallbacks callbacks;
    callbacks.messageReceived = [this](const ReceivedMqttMessage& message) { receiveMessage(message); };
    callbacks.statusChanged = [this](const MqttLinkStatus& status) { linkStatusViewModel_.updateLinkStatus(status);
        messagePanel_.updateLink(status);
    };
    callbacks.deliveryUpdated = [this](const MqttDeliveryUpdate& update) { messagePanel_.updateDelivery(update); };
    mqttTransport_.setCallbacks(std::move(callbacks));
    const auto subscription = mqttTransport_.subscribe(protocol::MqttTopicRegistry::subscriptions(simulation));
    if (!subscription.ok()) {
        qCritical() << subscription.error().message.c_str();
        return false;
    }
    const auto connection = mqttTransport_.start(config.mqttEndpoint);
    if (!connection.ok()) qCritical() << connection.error().message.c_str();
    return connection.ok();
}

void AppBootstrap::receiveMessage(const ReceivedMqttMessage& message) {
    const auto decoded = protocolCodec_.decode(message);
    if (!decoded.ok()) {
        qWarning() << decoded.error().message.c_str();
        return;
    }
    for (const auto& issue : decoded.value().fieldErrors)
        qWarning() << issue.fieldName.c_str() << issue.error.message.c_str();
    messagePanel_.receive(decoded.value());
    bool changed = false;
    for (const auto& update : decoded.value().stateUpdates) {
        if (const auto* robotUpdate = std::get_if<RobotDynamicUpdate>(&update))
            changed |= robotStateStore_.applyDynamicUpdate(*robotUpdate);
    }
    if (changed) stateReader_.notifyStateChanged();
}
}
