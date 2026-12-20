// 用途：表 2-1 的收发白名单。
// 开发说明：只给模拟主题添加前缀，正式主题保持大小写。
#include "terminal/protocol/MqttTopicRegistry.h"

namespace terminal::protocol {
const std::vector<std::string>& MqttTopicRegistry::incoming() {
    static const std::vector<std::string> names{
        "GameStatus",
        "GlobalUnitStatus",
        "GlobalLogisticsStatus",
        "GlobalSpecialMechanism",
        "Event",
        "RobotInjuryStat",
        "RobotRespawnStatus",
        "RobotStaticStatus",
        "RobotDynamicStatus",
        "RobotModuleStatus",
        "RobotPosition",
        "Buff",
        "PenaltyInfo",
        "RobotPathPlanInfo",
        "MapClickInfo",
        "RadarInfoToClient",
        "CustomByteBlock",
        "TechCoreMotionStateSync",
        "RobotPerformanceSelectionSync",
        "RuneStatusSync",
        "SentryStatusSync",
        "DartSelectTargetStatusSync",
        "SentryCtrlResult"
    };
    return names;
}

const std::vector<std::string>& MqttTopicRegistry::outgoing() {
    static const std::vector<std::string> names{
        "KeyboardMouseControl",
        "CustomControl",
        "MapClickCmd",
        "AssemblyCommand",
        "RobotPerformanceSelectionCommand",
        "CommonCommand",
        "RuneActivateCommand",
        "DartCommand",
        "SentryCtrlCommand"
    };
    return names;
}

std::string MqttTopicRegistry::wireTopic(const std::string& name, bool simulation) {
    return simulation ? "rcs2027/simulation/" + name : name;
}

std::vector<std::string> MqttTopicRegistry::subscriptions(bool simulation) {
    auto topics = incoming();
    for (auto& name : topics) name = wireTopic(name, simulation);
    return topics;
}

const std::string& MqttTopicRegistry::simulatedRobotStatus() {
    static const auto topic = wireTopic("RobotDynamicStatus", true);
    return topic;
}

std::vector<std::string> MqttTopicRegistry::simulationTopics() {
    return subscriptions(true);
}
}
