// 用途：统一声明本机模拟消息的订阅名和匹配规则。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/protocol/MqttTopicRegistry.h"

namespace terminal::protocol {
const std::string& MqttTopicRegistry::simulatedRobotStatus() {
    static const std::string topic = "rcs2027/simulation/RobotDynamicStatus";
    return topic;
}

std::vector<std::string> MqttTopicRegistry::simulationTopics() {
    return {simulatedRobotStatus()};
}
}
