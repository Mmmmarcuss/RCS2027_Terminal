// 用途：校验来源并按表 2-1 分派下行消息，保留单包字段和原始字节。
// 开发说明：通用面板使用 Protobuf JSON，专用状态与事件继续走强类型接口。
#include "terminal/protocol/ProtocolCodec.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include "robomaster2027.qpb.h"
#include <QProtobufSerializer>
#include <QProtobufJsonSerializer>
#include <algorithm>
#include <cmath>


namespace terminal::protocol {
namespace {
using DecodeResult = OperationResult<DecodedMessageContents>;

template<class Packet>
DecodeResult decodePacket(const ReceivedMqttMessage& message, const std::string& name, const MapCalibration& calibration = {}) {
    Packet status;
    QProtobufSerializer serializer;
    const QByteArray payload(reinterpret_cast<const char*>(message.payload.data()), message.payload.size());
    if (!status.deserialize(&serializer, payload))
        return DecodeResult::failure({OperationErrorCode::InvalidPayload, "Invalid " + name});

    DecodedMessageContents contents;
    contents.messageName = name;
    contents.rawPayload = message.payload;
    QProtobufJsonSerializer json;
    contents.fieldsJson = status.serialize(&json).toStdString();
    if constexpr (std::is_same_v<Packet, CustomByteBlock>) {
        if (status.hasData()) {
            const auto data = status.data();
            if (data.size() > 300)
                return DecodeResult::failure({OperationErrorCode::InvalidPayload, "CustomByteBlock > 300 bytes"});
            contents.customRobotPayload = RobotCustomPayload{message.session.boundRobotId, message.sourceInfo,
                ByteBuffer(data.begin(), data.end())};
        }
    } else if constexpr (std::is_same_v<Packet, GameStatus>) {
        MatchUpdate match;
        match.sourceInfo = message.sourceInfo;
        if (status.hasCurrentRound()) match.currentRound = status.currentRound();
        if (status.hasTotalRounds()) match.totalRounds = status.totalRounds();
        if (status.hasRedScore()) match.redScore = status.redScore();
        if (status.hasBlueScore()) match.blueScore = status.blueScore();
        if (status.hasCurrentStage()) match.stageCode = status.currentStage();
        if (status.hasStageCountdownSec()) match.remainingSeconds = status.stageCountdownSec();
        if (status.hasStageElapsedSec()) match.elapsedSeconds = status.stageElapsedSec();
        if (status.hasIsPaused()) match.isPaused = status.isPaused();
        if (status.hasGameResult()) match.gameResult = status.gameResult();
        if (status.hasEndReason()) match.endReason = status.endReason();
        contents.stateUpdates.emplace_back(match);
    } else if constexpr (std::is_same_v<Packet, GlobalSpecialMechanism>) {
        if (status.mechanismId().size()!=status.mechanismTimeSec().size())
            return DecodeResult::failure({OperationErrorCode::InvalidPayload,"Mismatched mechanism IDs and times"});
    } else if constexpr (std::is_same_v<Packet, RobotPosition>) {
        RobotPositionUpdate position;
        position.sourceInfo = message.sourceInfo;
        position.robotId = message.session.boundRobotId;
        if (status.hasRobotId()) position.robotId.value = status.robotId();
        position.coordinateFrame.frameId = "world";
        if (!arena::isRobot(position.robotId.value))
            return DecodeResult::failure({OperationErrorCode::InvalidPayload, "Invalid position robot ID"});
        // 平面坐标必须来自同一包，未提供高度不会写成 0。
        const double scale=calibration.positionMetersPerUnit;
        if (status.hasX() && status.hasY() && arena::contains(status.x()*scale,status.y()*scale)) {
            CartesianPosition point{status.x()*scale,status.y()*scale,{}};
            if (status.hasZ() && std::isfinite(status.z())) point.zMeters=status.z()*scale;
            position.position=point;
        } else if (status.hasX() || status.hasY()) {
            contents.fieldErrors.push_back({"x/y",{OperationErrorCode::InvalidPayload,"Incomplete or outside field"}});
        }
        if (status.hasYaw() && std::isfinite(status.yaw()))
            position.yawRadians = std::remainder(double(status.yaw()),360.0) * 3.141592653589793 / 180.0;
        if (position.position || position.yawRadians) contents.stateUpdates.emplace_back(position);
    } else if constexpr (std::is_same_v<Packet, Event> || std::is_same_v<Packet, PenaltyInfo>
                         || std::is_same_v<Packet, SentryCtrlResult>) {
        TerminalEvent event;
        event.sourceInfo = message.sourceInfo;
        event.description = contents.fieldsJson;
        if constexpr (std::is_same_v<Packet, Event>) {
            event.eventType = TerminalEventType::OfficialEvent;
            if (status.hasEventId()) event.officialEventCode = status.eventId();
        } else if constexpr (std::is_same_v<Packet, PenaltyInfo>) {
            event.eventType = TerminalEventType::Penalty;
            event.severity = EventSeverity::Warning;
            if (status.hasPenaltyType()) event.officialEventCode = status.penaltyType();
        } else {
            event.eventType = TerminalEventType::CommandChanged;
            if (status.hasCommandId()) event.officialEventCode = status.commandId();
        }
        contents.events.push_back(std::move(event));
    } else if constexpr (std::is_same_v<Packet, RobotPathPlanInfo>) {
        const auto valid = [](const auto& values) {
            return values.size() == 49 && std::all_of(values.begin(), values.end(),
                [](int value) { return value >= -128 && value <= 127; });
        };
        if (!valid(status.offsetX()) || !valid(status.offsetY()) || !status.hasStartPosX()
            || !status.hasStartPosY() || status.startPosX()>280 || status.startPosY()>150 ||
            !status.hasSenderId() || !arena::isRobot(status.senderId()) ||
            (status.senderId()>=100)!=(message.session.boundRobotId.value>=100) ||
            !status.hasIntention() || status.intention()<1 || status.intention()>3)
            return DecodeResult::failure({OperationErrorCode::InvalidPayload, "Invalid RobotPathPlanInfo"});
        PlannedPath path;
        path.sender={status.senderId()};
        path.intention=status.intention();
        path.points[0]={status.startPosX()/10.0,status.startPosY()/10.0};
        const auto dx=status.offsetX(), dy=status.offsetY();
        for (int i=0;i<49;++i) {
            // MQTT 第 65 页按起点偏移，常规链路逐点增量仅作可选标定。
            const auto base=path.points[calibration.pathOffsetsFromPrevious ? i : 0];
            const auto x=base.x+dx.at(i)*calibration.pathMetersPerOffset;
            const auto y=base.y+dy.at(i)*calibration.pathMetersPerOffset;
            // 逐点相加可能产生极小舍入误差；明显越界的整条路线不替换上一次有效值。
            if (x < -1e-8 || x > arena::width+1e-8 || y < -1e-8 || y > arena::height+1e-8)
                return DecodeResult::failure({OperationErrorCode::InvalidPayload,"Path outside battlefield"});
            path.points[i+1]={std::clamp(x,0.0,arena::width),std::clamp(y,0.0,arena::height)};
        }
        contents.stateUpdates.emplace_back(MapUpdate{message.sourceInfo,path});
    } else if constexpr (std::is_same_v<Packet, MapClickInfo>) {
        if (!status.hasRobotId() || status.robotId().size()!=7 || !status.hasMode() ||
            !status.hasType() || !status.hasIsSendAll() ||
            (status.type()==1 && (!status.hasMapX() || !status.hasMapY())))
            return DecodeResult::failure({OperationErrorCode::InvalidPayload,"Incomplete MapClickInfo"});
        MapMarkIntent mark;
        mark.sendScope=status.isSendAll();
        const auto ids=status.robotId();
        std::copy(ids.cbegin(),ids.cend(),mark.robotIds.begin());
        mark.mode=status.mode();
        mark.markType=status.type();
        if (status.hasEnemyId()) mark.enemyId=status.enemyId();
        if (status.hasAscii()) mark.ascii=status.ascii();
        if (status.hasMapX()) mark.mapX=status.mapX()*calibration.markMetersPerUnit;
        if (status.hasMapY()) mark.mapY=status.mapY()*calibration.markMetersPerUnit;
        if (!arena::validMark(mark,message.session.boundRobotId.value))
            return DecodeResult::failure({OperationErrorCode::InvalidPayload,"Invalid MapClickInfo"});
        contents.stateUpdates.emplace_back(MapUpdate{message.sourceInfo,mark});
    } else if constexpr (std::is_same_v<Packet, RadarInfoToClient>) {
        // V1.0.0 第 68 页的外层声明不完整。正式包只保留原始数据。
        if (message.session.runMode==RunMode::Simulation) {
            const auto values=status.radarSingleRobotInfo();
            if (values.size()!=24)
                return DecodeResult::failure({OperationErrorCode::InvalidPayload,"Expected eight simulated radar triples"});
            RadarScan scan{};
            for (int i=0;i<8;++i) {
                const bool blue=(message.session.boundRobotId.value>=100)==(i>=4);
                auto& contact=scan[i];
                contact.robotId.value=(blue?100:0)+arena::numbers[i%4];
                contact.position={values.at(i*3)/100.0,values.at(i*3+1)/100.0};
                contact.highlight=values.at(i*3+2);
                if (contact.highlight>2 || (contact.highlight!=2 && !arena::contains(contact.position.x,contact.position.y)))
                    return DecodeResult::failure({OperationErrorCode::InvalidPayload,"Invalid simulated radar contact"});
            }
            contents.stateUpdates.emplace_back(MapUpdate{message.sourceInfo,scan});
        }
    } else if constexpr (std::is_same_v<Packet, RobotDynamicStatus>) {
        RobotDynamicUpdate robotUpdate;
        robotUpdate.robotId = message.session.boundRobotId;
        robotUpdate.sourceInfo = message.sourceInfo;
        bool hasUpdate = false;

        // 浮点异常只丢弃当前字段，同包中的其他有效值仍然交给状态层。
        auto readFloat = [&](std::optional<float>& field, float value, const char* fieldName) {
            if (!std::isfinite(value)) {
                contents.fieldErrors.push_back({fieldName, {OperationErrorCode::InvalidPayload, "Non-finite float"}});
                return;
            }
            field = value;
            hasUpdate = true;
        };
        if (status.hasCurrentHealth()) {
            robotUpdate.currentHealth = status.currentHealth();
            hasUpdate = true;
        }
        if (status.hasCurrentHeat())
            readFloat(robotUpdate.currentHeat, status.currentHeat(), "current_heat");
        if (status.hasLastProjectileFireRate())
            readFloat(robotUpdate.lastProjectileFireRate, status.lastProjectileFireRate(), "last_projectile_fire_rate");
        if (status.hasReserved()) {
            robotUpdate.reserved = status.reserved();
            hasUpdate = true;
        }
        if (status.hasCurrentBufferEnergy()) {
            robotUpdate.currentBufferEnergy = status.currentBufferEnergy();
            hasUpdate = true;
        }
        if (status.hasCurrentExperience()) {
            robotUpdate.currentExperience = status.currentExperience();
            hasUpdate = true;
        }
        if (status.hasExperienceForUpgrade()) {
            robotUpdate.experienceForUpgrade = status.experienceForUpgrade();
            hasUpdate = true;
        }
        if (status.hasTotalProjectilesFired()) {
            robotUpdate.totalProjectilesFired = status.totalProjectilesFired();
            hasUpdate = true;
        }
        if (status.hasRemainingAmmo()) {
            robotUpdate.remainingAmmo = status.remainingAmmo();
            hasUpdate = true;
        }
        if (status.hasIsOutOfCombat()) {
            robotUpdate.isOutOfCombat = status.isOutOfCombat();
            hasUpdate = true;
        }
        if (status.hasOutOfCombatCountdown()) {
            robotUpdate.outOfCombatCountdown = status.outOfCombatCountdown();
            hasUpdate = true;
        }
        if (status.hasCanRemoteHeal()) {
            robotUpdate.canRemoteHeal = status.canRemoteHeal();
            hasUpdate = true;
        }
        if (status.hasCanRemoteAmmo()) {
            robotUpdate.canRemoteAmmo = status.canRemoteAmmo();
            hasUpdate = true;
        }
        if (hasUpdate) contents.stateUpdates.emplace_back(std::move(robotUpdate));
    }
    return DecodeResult::success(std::move(contents));
}
}

OperationResult<DecodedMessageContents> ProtocolCodec::decode(const ReceivedMqttMessage& message) const {
    const bool simulation = message.session.runMode == RunMode::Simulation;
    if ((!simulation && message.session.runMode != RunMode::Competition) || !message.session.boundRobotId.value
        || message.sourceInfo.sourceKind != (simulation ? DataSourceKind::Simulator : DataSourceKind::Official)
        || message.sourceInfo.sessionGeneration != message.session.sessionGeneration)
        return DecodeResult::failure({OperationErrorCode::WrongSession, "Invalid MQTT session"});
    if (message.isRetained)
        return DecodeResult::failure({OperationErrorCode::StaleData, "Retained sample ignored"});
    const auto prefix = MqttTopicRegistry::wireTopic("", simulation);
    if (message.topic.compare(0, prefix.size(), prefix) != 0)
        return DecodeResult::failure({OperationErrorCode::Unsupported, "Wrong topic prefix"});
    const auto name = message.topic.substr(prefix.size());
    if (name == "GameStatus") return decodePacket<GameStatus>(message, name);
    if (name == "GlobalUnitStatus") return decodePacket<GlobalUnitStatus>(message, name);
    if (name == "GlobalLogisticsStatus") return decodePacket<GlobalLogisticsStatus>(message, name);
    if (name == "GlobalSpecialMechanism") return decodePacket<GlobalSpecialMechanism>(message, name);
    if (name == "Event") return decodePacket<Event>(message, name);
    if (name == "RobotInjuryStat") return decodePacket<RobotInjuryStat>(message, name);
    if (name == "RobotRespawnStatus") return decodePacket<RobotRespawnStatus>(message, name);
    if (name == "RobotStaticStatus") return decodePacket<RobotStaticStatus>(message, name);
    if (name == "RobotDynamicStatus") return decodePacket<RobotDynamicStatus>(message, name);
    if (name == "RobotModuleStatus") return decodePacket<RobotModuleStatus>(message, name);
    if (name == "RobotPosition") return decodePacket<RobotPosition>(message, name, mapCalibration_);
    if (name == "Buff") return decodePacket<Buff>(message, name);
    if (name == "PenaltyInfo") return decodePacket<PenaltyInfo>(message, name);
    if (name == "RobotPathPlanInfo") return decodePacket<RobotPathPlanInfo>(message, name, mapCalibration_);
    if (name == "MapClickInfo") return decodePacket<MapClickInfo>(message, name, mapCalibration_);
    if (name == "RadarInfoToClient") {
        if (simulation) return decodePacket<RadarInfoToClient>(message, name);
        // 实机外层尚未确认，不让临时模拟格式影响原包留存。
        DecodedMessageContents raw;
        raw.messageName=name;
        raw.fieldsJson="{}";
        raw.rawPayload=message.payload;
        return DecodeResult::success(std::move(raw));
    }
    if (name == "CustomByteBlock") return decodePacket<CustomByteBlock>(message, name);
    if (name == "TechCoreMotionStateSync") return decodePacket<TechCoreMotionStateSync>(message, name);
    if (name == "RobotPerformanceSelectionSync") return decodePacket<RobotPerformanceSelectionSync>(message, name);
    if (name == "RuneStatusSync") return decodePacket<RuneStatusSync>(message, name);
    if (name == "SentryStatusSync") return decodePacket<SentryStatusSync>(message, name);
    if (name == "DartSelectTargetStatusSync") return decodePacket<DartSelectTargetStatusSync>(message, name);
    if (name == "SentryCtrlResult") return decodePacket<SentryCtrlResult>(message, name);
    return DecodeResult::failure({OperationErrorCode::Unsupported, "Unknown topic"});
}
}
