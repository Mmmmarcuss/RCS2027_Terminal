// 用途：统一声明正式与模拟消息的订阅名和匹配规则。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include <string>
#include <vector>

namespace terminal::protocol {
class MqttTopicRegistry {
public:
    static const std::vector<std::string>& incoming();
    static const std::vector<std::string>& outgoing();
    static std::string wireTopic(const std::string& name, bool simulation);
    static std::vector<std::string> subscriptions(bool simulation);
    static const std::string& simulatedRobotStatus();
    static std::vector<std::string> simulationTopics();
};
}
