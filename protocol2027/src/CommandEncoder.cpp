// 用途：将九种操作意图转换为表 2-1 的上行二进制消息。
// 开发说明：这里验证字段，连接代次、模拟前缀与限频交给发送端。
#include "terminal/protocol/ProtocolCodec.h"
#include "robomaster2027.qpb.h"
#include <QProtobufSerializer>
#include <cmath>

namespace terminal::protocol {
namespace {
using EncodeResult = OperationResult<EncodedMqttCommand>;

bool validMapMark(const MapMarkIntent& v) {
    if (v.sendScope > 2 || v.mode < 1 || v.mode > 4 || v.markType < 1 || v.markType > 2
        || !std::isfinite(v.mapX) || !std::isfinite(v.mapY) || (v.markType == 2 && !v.enemyId)
        || (!v.sendScope && !v.robotIds.front())) return false;
    bool padding = false;
    for (auto id : v.robotIds) {
        if (!id) padding = true;
        else if (padding) return false;
    }
    return v.mode != 4 || (v.ascii >= 'C' && v.ascii <= 'L') || v.ascii == 'N'
        || v.ascii == 'O' || (v.ascii >= 'Q' && v.ascii <= 'Z');
}

template<class Packet>
EncodeResult serializeCommand(const char* name, const Packet& packet, MqttQos qos) {
    QProtobufSerializer serializer;
    const auto bytes = packet.serialize(&serializer);
    if (bytes.isEmpty()) return EncodeResult::failure({OperationErrorCode::InvalidPayload, name});
    return EncodeResult::success({name, ByteBuffer(bytes.begin(), bytes.end()), qos, false});
}
}

OperationResult<EncodedMqttCommand> ProtocolCodec::encode(const CommandIntent& command) const {
    if (const auto* intent = std::get_if<KeyboardMouseIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.keyboardMask <= 65535))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid KeyboardMouseControl"});
        KeyboardMouseControl packet;
        packet.setMouseX(v.mouseX);
        packet.setMouseY(v.mouseY);
        packet.setMouseZ(v.mouseZ);
        packet.setLeftButtonDown(v.isLeftButtonDown);
        packet.setRightButtonDown(v.isRightButtonDown);
        packet.setKeyboardValue(v.keyboardMask);
        packet.setMidButtonDown(v.isMiddleButtonDown);
        return serializeCommand("KeyboardMouseControl", packet, MqttQos::AtMostOnce);
    }
    if (const auto* intent = std::get_if<CustomControlIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.data.size() <= 60))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid CustomControl"});
        CustomControl packet;
        packet.setData(QByteArray(reinterpret_cast<const char*>(v.data.data()), v.data.size()));
        return serializeCommand("CustomControl", packet, MqttQos::AtMostOnce);
    }
    if (const auto* intent = std::get_if<MapMarkIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(validMapMark(v)))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid MapClickCmd"});
        MapClickCmd packet;
        packet.setIsSendAll(v.sendScope);
        packet.setRobotId(QByteArray(reinterpret_cast<const char*>(v.robotIds.data()), v.robotIds.size()));
        packet.setMode(v.mode);
        packet.setEnemyId(v.enemyId);
        packet.setAscii(v.ascii);
        packet.setType(v.markType);
        packet.setMapX(v.mapX);
        packet.setMapY(v.mapY);
        return serializeCommand("MapClickCmd", packet, MqttQos::AtLeastOnce);
    }
    if (const auto* intent = std::get_if<AssemblyIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.operation <= 2))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid AssemblyCommand"});
        AssemblyCommand packet;
        packet.setOperation(v.operation);
        packet.setDifficulty(v.difficulty);
        return serializeCommand("AssemblyCommand", packet, MqttQos::AtLeastOnce);
    }
    if (const auto* intent = std::get_if<PerformanceSelectionIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.shooter >= 1 && v.shooter <= 2 && v.chassis >= 1 && v.chassis <= 2 && v.sentryControl <= 1))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid RobotPerformanceSelectionCommand"});
        RobotPerformanceSelectionCommand packet;
        packet.setShooter(v.shooter);
        packet.setChassis(v.chassis);
        packet.setSentryControl(v.sentryControl);
        return serializeCommand("RobotPerformanceSelectionCommand", packet, MqttQos::AtLeastOnce);
    }
    if (const auto* intent = std::get_if<CommonCommandIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.commandType >= 1 && v.commandType <= 6 && (v.commandType != 1 || v.parameter % 10 == 0)))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid CommonCommand"});
        CommonCommand packet;
        packet.setCmdType(v.commandType);
        packet.setParam(v.parameter);
        return serializeCommand("CommonCommand", packet, MqttQos::AtLeastOnce);
    }
    if (const auto* intent = std::get_if<RuneActivateIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.activate == 1))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid RuneActivateCommand"});
        RuneActivateCommand packet;
        packet.setActivate(v.activate);
        return serializeCommand("RuneActivateCommand", packet, MqttQos::AtLeastOnce);
    }
    if (const auto* intent = std::get_if<DartIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.targetId >= 1 && v.targetId <= 5))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid DartCommand"});
        DartCommand packet;
        packet.setTargetId(v.targetId);
        packet.setOpen(v.open);
        packet.setLaunchConfirm(v.launchConfirm);
        return serializeCommand("DartCommand", packet, MqttQos::AtLeastOnce);
    }
    if (const auto* intent = std::get_if<SentryIntent>(&command.payload)) {
        const auto& v = *intent;
        if (!(v.commandId == 1 || (v.commandId >= 3 && v.commandId <= 12)))
            return EncodeResult::failure({OperationErrorCode::InvalidArgument, "Invalid SentryCtrlCommand"});
        SentryCtrlCommand packet;
        packet.setCommandId(v.commandId);
        return serializeCommand("SentryCtrlCommand", packet, MqttQos::AtLeastOnce);
    }
    return EncodeResult::failure({OperationErrorCode::Unsupported, "Unknown command"});
}
}
