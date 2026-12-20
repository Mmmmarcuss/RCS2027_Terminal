// 用途：将本机模拟配置转换为公共连接参数。
// 开发说明：没有显式选择配置时保持离线，正式通信待协议核验后开放。
#pragma once
#include "terminal/MqttTransportTypes.h"
#include <QString>

namespace terminal::app {
struct AppConfig {
    MqttEndpoint mqttEndpoint;
    bool networkEnabled = false;
    Milliseconds robotFieldTimeout{5000};
};

class AppConfigLoader {
public:
    static OperationResult<AppConfig> load(const QString& path);
};
}
