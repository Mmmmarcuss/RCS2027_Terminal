// 用途：持有各模块并连接接收、解析、状态和展示入口。
// 开发说明：按依赖顺序声明成员，让界面先于展示模型销毁。
#pragma once
#include "AppConfigLoader.h"
#include "MessagePanel.h"
#include "terminal/view_models/MapCoordinateTransform.h"
#include "terminal/view_models/MapViewModel.h"
#include "terminal/view_models/MatchViewModel.h"
#include "terminal/video/VideoReceiver.h"
#include "terminal/view_models/VideoPresenter.h"
#include "terminal/protocol/ProtocolCodec.h"
#include "terminal/state_management/StateUpdateDispatcher.h"
#include "terminal/transport/MqttTransport.h"
#include "terminal/view_models/LinkStatusViewModel.h"
#include "terminal/view_models/RobotViewModel.h"
#include <QQmlApplicationEngine>
#include <QTimer>

namespace terminal::app {
class AppBootstrap {
public:
    ~AppBootstrap();
    const auto& topicStatistics() const { return statistics_; }
    const auto& states() const { return stateReader_; }
    MessagePanel& messagePanel() { return messagePanel_; }
    bool start(const AppConfig& config, const QString& videoPath = {});
private:
    void receiveMessage(const ReceivedMqttMessage& message);
    protocol::ProtocolCodec protocolCodec_;
    state_management::RobotStateStore robotStateStore_;
    state_management::MatchStateStore match_;
    state_management::BattlefieldStateStore battlefield_;
    state_management::StateReader stateReader_{robotStateStore_,match_,battlefield_};
    state_management::StateUpdateDispatcher dispatcher_{robotStateStore_,match_,battlefield_,stateReader_};
    std::map<std::string,state_management::TopicStatistics> statistics_;
    view_models::RobotViewModel robotViewModel_;
    view_models::LinkStatusViewModel linkStatusViewModel_;
    view_models::MatchViewModel matchViewModel_;
    view_models::MapCoordinateTransform mapGeometry_;
    view_models::MapViewModel mapViewModel_;
    SubscriptionId mapSubscription_ = 0;
    SubscriptionId matchSubscription_ = 0;
    SubscriptionId subscriptionId_ = 0;
    transport::MqttTransport mqttTransport_;
    MessagePanel messagePanel_;
    QTimer expiryTimer_;
    video::VideoReceiver videoReceiver_;
    view_models::VideoPresenter videoPresenter_{videoReceiver_};
    QQmlApplicationEngine qmlEngine_;
};
}
