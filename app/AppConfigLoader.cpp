// 用途：启动前检查配置文件和MQTT 端点。
// 开发说明：无效的机器人编号、超时或端口直接报错，避免静默连接错误的数据源。
#include "AppConfigLoader.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <limits>

namespace terminal::app {
OperationResult<AppConfig> AppConfigLoader::load(const QString& path) {
    using ConfigResult = OperationResult<AppConfig>;
    AppConfig config;
    if (path.isEmpty()) return ConfigResult::success(config);
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return ConfigResult::failure({OperationErrorCode::IoError, "Cannot open config"});
    const auto profile = QJsonDocument::fromJson(file.readAll()).object();
    const bool competition = profile.value("mode").toString() == "competition";
    if ((!competition && profile.value("mode").toString() != "simulation") || !profile.value("networkEnabled").isBool())
        return ConfigResult::failure({OperationErrorCode::InvalidArgument, "Invalid mode or networkEnabled"});
    config.networkEnabled = profile.value("networkEnabled").toBool();
    const auto mqtt = profile.value("mqtt").toObject();
    const int port = mqtt.value("port").toInt();
    const auto robotId = profile.value("boundRobotId").toInteger();
    // 兼容第一阶段的本地配置，每个字段按自己的最近接收时间计时。
    const int timeout = profile.value(profile.contains("robotFieldTimeoutMs")
        ? "robotFieldTimeoutMs" : "healthTimeoutMs").toInt();
    const auto clientId = mqtt.value("clientId").toString().trimmed();
    const auto host = mqtt.value("host").toString();
    const bool validHost = competition
        ? config.networkEnabled && host == "192.168.12.1" && port == 3333 && clientId == QString::number(robotId)
        : host == "127.0.0.1";
    if (!validHost || port <= 0 || port > 65535 || clientId.isEmpty()
        || robotId <= 0 || robotId > std::numeric_limits<std::uint32_t>::max() || timeout <= 0)
        return ConfigResult::failure({OperationErrorCode::InvalidArgument, "Check MQTT settings, boundRobotId and robotFieldTimeoutMs"});
    const auto map=profile.value("map").toObject();
    const auto role=map.value("role").toString(competition?"observer":"gunner");
    if (role=="gunner") config.mapRole=MapRole::Gunner;
    else if (role=="semiAutomatic") config.mapRole=MapRole::SemiAutomatic;
    else if (role!="observer")
        return ConfigResult::failure({OperationErrorCode::InvalidArgument,"Unknown map role"});
    auto& calibration=config.mapCalibration;
    auto readNumber=[&](const char* key,double& value,double low,double high) {
        if (!map.contains(key)) return true;
        if (!map.value(key).isDouble()) return false;
        value=map.value(key).toDouble();
        return value>=low && value<=high;
    };
    auto readBool=[&](const char* key,bool& value) {
        if (!map.contains(key)) return true;
        value=map.value(key).toBool();
        return map.value(key).isBool();
    };
    if ((profile.contains("map") && !profile.value("map").isObject()) ||
        (map.contains("role") && !map.value("role").isString()) ||
        !readNumber("positionMetersPerUnit",calibration.positionMetersPerUnit,0.0001,10) ||
        !readNumber("markMetersPerUnit",calibration.markMetersPerUnit,0.0001,10) ||
        !readNumber("pathMetersPerOffset",calibration.pathMetersPerOffset,0.0001,10) ||
        !readNumber("northOffsetDegrees",calibration.northOffsetDegrees,-360,360) ||
        !readBool("yawClockwise",calibration.yawClockwise) ||
        !readBool("pathOffsetsFromPrevious",calibration.pathOffsetsFromPrevious))
        return ConfigResult::failure({OperationErrorCode::InvalidArgument,"Invalid map calibration"});
    auto& endpoint = config.mqttEndpoint;
    endpoint.host = host.toStdString();
    endpoint.port = static_cast<std::uint16_t>(port);
    endpoint.clientId = clientId.toStdString();
    endpoint.session.boundRobotId.value = static_cast<std::uint32_t>(robotId);
    endpoint.session.runMode = competition ? RunMode::Competition : RunMode::Simulation;
    config.robotFieldTimeout = Milliseconds(timeout);
    return ConfigResult::success(config);
}
}
