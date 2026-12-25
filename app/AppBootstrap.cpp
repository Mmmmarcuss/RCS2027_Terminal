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
    stateReader_.unsubscribe(mapSubscription_);
    stateReader_.unsubscribe(matchSubscription_);
    stateReader_.unsubscribe(subscriptionId_);
}

bool AppBootstrap::start(const AppConfig& config, const QString& videoPath) {
    const auto robotId = config.mqttEndpoint.session.boundRobotId;
    messagePanel_.boundId=robotId.value;
    dispatcher_.configure(robotId,config.robotFieldTimeout);
    matchSubscription_ = stateReader_.subscribeChanges(state_management::StateCategory::Match,
        [this](const auto&) { matchViewModel_.updateFromSnapshot(stateReader_.matchSnapshot()); });
    subscriptionId_ = stateReader_.subscribeChanges(state_management::StateCategory::Robot,
        [this,robotId](const state_management::StateChange& change) {
            if (!change.robotId || *change.robotId==robotId)
                robotViewModel_.updateFromSnapshot(stateReader_.robotSnapshotFor(robotId));
        });

    const bool simulation = config.mqttEndpoint.session.runMode == RunMode::Simulation;
    protocolCodec_.setMapCalibration(config.mapCalibration);
    mqttTransport_.setMapRole(config.mapRole);
    mapViewModel_.configure(robotId,config.mapRole,config.mapCalibration);
    mapSubscription_ = stateReader_.subscribeChanges(state_management::StateCategory::Position,
        [this](const state_management::StateChange& change) {
            if (change.category==state_management::StateCategory::All) emit mapViewModel_.resetSelection();
            mapViewModel_.updateFromSnapshot(stateReader_.snapshot());
        });
    QObject::connect(&messagePanel_,&MessagePanel::stateChanged,&mapViewModel_,[this] {
        const auto status=messagePanel_.status();
        mapViewModel_.updateGlobalStatus(status.value("GlobalUnitStatus").toMap(),messagePanel_.teamHealth(),
                                         status.value("GlobalSpecialMechanism").toMap());
    });
    messagePanel_.submit = [this, simulation, robotId, role=config.mapRole](const CommandIntent& command) {
        if (const auto* mark=std::get_if<MapMarkIntent>(&command.payload);
            mark && !maySendMark(*mark,role,robotId.value))
            return OperationStatus::failure({OperationErrorCode::PermissionDenied,
                "地图标记不符合当前角色、接收方或目标限制"});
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
    context->setContextProperty("udpVideo", videoPath == QStringLiteral("udp:3334"));
    context->setContextProperty("videoEnabled", !videoPath.isEmpty());
    context->setContextProperty("videoPresenter", &videoPresenter_);
    context->setContextProperty("messagePanel", &messagePanel_);
    context->setContextProperty("mapGeometry", &mapGeometry_);
    context->setContextProperty("mapViewModel", &mapViewModel_);
    context->setContextProperty("competitionMode", !simulation && config.networkEnabled);
    context->setContextProperty("matchViewModel", &matchViewModel_);
    context->setContextProperty("robotViewModel", &robotViewModel_);
    context->setContextProperty("linkStatusViewModel", &linkStatusViewModel_);
    context->setContextProperty("boundRobotId", robotId.value);
    context->setContextProperty("simulationEnabled", config.networkEnabled);
    qmlEngine_.load(QUrl(QStringLiteral("qrc:/ui/App.qml")));
    if (qmlEngine_.rootObjects().isEmpty()) return false;
    if (videoPath == QStringLiteral("udp:3334")) videoReceiver_.startUdp(3334);
    else if (!videoPath.isEmpty()) videoReceiver_.startFile(videoPath.toStdString());
    if (!config.networkEnabled) return true;

    QObject::connect(&expiryTimer_, &QTimer::timeout, &expiryTimer_, [this] {
        dispatcher_.tick(std::chrono::steady_clock::now());
    });
    expiryTimer_.start(50);

    MqttCallbacks callbacks;
    // Qt MQTT 和计时器同属主线程。入队时保留到达时间，出队时再次校验会话。
    callbacks.messageReceived = [this](const ReceivedMqttMessage& message) {
        statistics_[message.topic].received(std::chrono::steady_clock::now());
        QMetaObject::invokeMethod(&expiryTimer_, [this,message] { receiveMessage(message); },Qt::QueuedConnection);
    };
    callbacks.statusChanged = [this](const MqttLinkStatus& status) {
        dispatcher_.setSession(status.sessionGeneration,status.state==ConnectionState::Connected ||
            status.state==ConnectionState::Subscribing);
        linkStatusViewModel_.updateLinkStatus(status);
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
    auto& stats=statistics_.at(message.topic);
    --stats.pendingCount;
    if (!dispatcher_.accepts(message.sourceInfo)) {
        ++stats.rejectedCount;
        return;
    }
    const auto decoded = protocolCodec_.decode(message);
    if (!decoded.ok()) {
        ++stats.decodeErrorCount;
        qWarning() << decoded.error().message.c_str();
        return;
    }
    ++stats.decodedCount;
    stats.fieldErrorCount+=decoded.value().fieldErrors.size();
    for (const auto& issue : decoded.value().fieldErrors)
        qWarning() << issue.fieldName.c_str() << issue.error.message.c_str();
    messagePanel_.receive(decoded.value());
    bool applied=false;
    for (const auto& update:decoded.value().stateUpdates)
        applied |= dispatcher_.apply(update);
    if (applied) {
        ++stats.appliedCount;
        stats.lastAppliedAt=std::chrono::steady_clock::now();
    } else if (!decoded.value().stateUpdates.empty()) ++stats.rejectedCount;
}
}
