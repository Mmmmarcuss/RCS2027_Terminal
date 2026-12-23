// 用途：单独显示 MQTT 连接状态。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/view_models/LinkStatusViewModel.h"

namespace terminal::view_models {
void LinkStatusViewModel::updateLinkStatus(const MqttLinkStatus& linkStatus) {
    QString newConnectionText;
    switch (linkStatus.state) {
    case ConnectionState::Disconnected: newConnectionText = QStringLiteral("未连接"); break;
    case ConnectionState::Connecting: newConnectionText = QStringLiteral("正在连接"); break;
    case ConnectionState::Subscribing: newConnectionText = QStringLiteral("正在订阅"); break;
    case ConnectionState::Connected: newConnectionText = QStringLiteral("已连接"); break;
    case ConnectionState::Fault: newConnectionText = QStringLiteral("连接或订阅失败，等待重试"); break;
    }
    if (newConnectionText != connectionText_) {
        connectionText_ = newConnectionText;
        emit connectionTextChanged();
    }
}
}
