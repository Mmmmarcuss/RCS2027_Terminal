// 用途：将指定配置转换为公共连接参数。
// 开发说明：没有显式选择配置时保持离线，正式通信必须显式启用。
#pragma once
#include "terminal/MqttTransportTypes.h"
#include "terminal/MapTypes.h"
#include <QString>

namespace terminal::app {
struct AppConfig {
    MqttEndpoint mqttEndpoint;
    MapCalibration mapCalibration;
    MapRole mapRole = MapRole::Observer;
    bool networkEnabled = false;
    Milliseconds robotFieldTimeout{5000};
};

class AppConfigLoader {
public:
    static OperationResult<AppConfig> load(const QString& path);
};
}
