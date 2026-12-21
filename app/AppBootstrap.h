// 用途：持有各模块并连接接收、解析、状态和展示入口。
// 开发说明：按依赖顺序声明成员，让界面先于展示模型销毁。
#pragma once
#include "AppConfigLoader.h"
#include "MessagePanel.h"
#include "terminal/video/VideoReceiver.h"
#include "terminal/view_models/VideoPresenter.h"
#include "terminal/protocol/ProtocolCodec.h"
#include "terminal/state_management/StateReader.h"
#include "terminal/transport/MqttTransport.h"
#include "terminal/view_models/LinkStatusViewModel.h"
#include "terminal/view_models/RobotViewModel.h"
#include <QQmlApplicationEngine>
#include <QTimer>

namespace terminal::app {
class AppBootstrap {
public:
    ~AppBootstrap();
    MessagePanel& messagePanel() { return messagePanel_; }
    bool start(const AppConfig& config, const QString& videoPath = {});
private:
    void receiveMessage(const ReceivedMqttMessage& message);
    protocol::ProtocolCodec protocolCodec_;
    state_management::RobotStateStore robotStateStore_;
    state_management::StateReader stateReader_{robotStateStore_};
    view_models::RobotViewModel robotViewModel_;
    view_models::LinkStatusViewModel linkStatusViewModel_;
    SubscriptionId subscriptionId_ = 0;
    transport::MqttTransport mqttTransport_;
    MessagePanel messagePanel_;
    QTimer expiryTimer_;
    video::VideoReceiver videoReceiver_;
    view_models::VideoPresenter videoPresenter_{videoReceiver_};
    QQmlApplicationEngine qmlEngine_;
};
}
