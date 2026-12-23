// 用途：维护本地场景、消息编解码和可选的指令回馈。
// 开发说明：回馈只用于界面联调，不模拟裁判资格、经济或伤害规则。
#pragma once
#include "SamplePackets.h"
#include <QProtobufSerializer>
#include <QProtobufJsonSerializer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMap>
#include <functional>

namespace simulation {
using Fields = QJsonObject;
template<class Packet>
Fields toFields(const Packet& packet) {
    QProtobufJsonSerializer json;
    return QJsonDocument::fromJson(packet.serialize(&json)).object();
}

template<class Packet>
QByteArray encode(const Fields& fields) {
    Packet packet;
    QProtobufJsonSerializer json;
    QProtobufSerializer binary;
    if (!packet.deserialize(&json, QJsonDocument(fields).toJson(QJsonDocument::Compact))
        || toFields(packet) != fields) return {};
    return packet.serialize(&binary);
}

template<class Packet>
Fields decode(const QByteArray& data) {
    Packet packet;
    QProtobufSerializer binary;
    if (!packet.deserialize(&binary, data)) return {};
    return toFields(packet);
}

struct RefereeScenario {
    QMap<QString, Fields> packets;
    QMap<QString, QByteArray(*)(const Fields&)> encoders;
    QMap<QString, Fields(*)(const QByteArray&)> decoders{
        {"KeyboardMouseControl", decode<KeyboardMouseControl>},
        {"CustomControl", decode<CustomControl>},
        {"AssemblyCommand", decode<AssemblyCommand>},
        {"MapClickCmd", decode<MapClickCmd>},
        {"CommonCommand", decode<CommonCommand>},
        {"DartCommand", decode<DartCommand>},
        {"SentryCtrlCommand", decode<SentryCtrlCommand>},
        {"RuneActivateCommand", decode<RuneActivateCommand>},
        {"RobotPerformanceSelectionCommand", decode<RobotPerformanceSelectionCommand>}
    };

    RefereeScenario() {
        visitSamples([this](const char* name, const auto& packet) {
            packets[name] = toFields(packet);
            encoders[name] = encode<std::decay_t<decltype(packet)>>;
        });
    }

    static int interval(const QString& name) {
        if (name == "GameStatus") return 200;
        if (name == "RobotDynamicStatus") return 100;
        if (name == "CustomByteBlock") return 20;
        static const QStringList triggered{"Event", "PenaltyInfo", "MapClickInfo", "RobotPathPlanInfo",
                                           "RadarInfoToClient", "SentryCtrlResult"};
        return triggered.contains(name) ? 0 : 1000;
    }

    bool valid(const QString& name, const Fields& fields) const {
        if (!encoders.contains(name) || encoders.value(name)(fields).isEmpty()) return false;
        if (name == "CustomByteBlock" && QByteArray::fromBase64(fields["data"].toString().toLatin1()).size() > 300)
            return false;
        if (name == "MapClickInfo" && fields.contains("robotId")
            && QByteArray::fromBase64(fields["robotId"].toString().toLatin1()).size() != 7) return false;
        if (name == "RobotPathPlanInfo") {
            for (auto key : {"offsetX", "offsetY"}) {
                const auto list = fields[key].toArray();
                if (list.size() != 49) return false;
                for (const auto item : list)
                    if (item.toInt() < -128 || item.toInt() > 127) return false;
            }
        }
        return true;
    }

    Fields save() const {
        Fields result;
        for (auto it = packets.begin(); it != packets.end(); ++it) result[it.key()] = it.value();
        return result;
    }

    bool load(const Fields& data) {
        if (data.size() != packets.size()) return false;
        for (auto it = data.begin(); it != data.end(); ++it)
            if (!valid(it.key(), it.value().toObject())) return false;
        for (auto it = data.begin(); it != data.end(); ++it) packets[it.key()] = it.value().toObject();
        return true;
    }

    void advance(int seconds) {
        auto& game = packets["GameStatus"];
        if (game["isPaused"].toBool() || seconds <= 0) return;
        const int remaining = game.value("stageCountdownSec").toInt();
        if (remaining <= 0) return;
        const int step = qMin(remaining, seconds);
        game["stageCountdownSec"] = remaining - step;
        game["stageElapsedSec"] = qMin<qint64>(2147483647, game.value("stageElapsedSec").toInteger() + step);
        auto& revive=packets["RobotRespawnStatus"];
        if(revive.value("isPendingRespawn").toBool()){
            auto& robot=packets["RobotStaticStatus"];
            auto& global=packets["GlobalUnitStatus"];
            const int rate=global.value("baseHealth").toInteger(10000)<4000?4:1;
            const auto total=revive.value("totalRespawnProgress").toInteger();
            auto current=revive.value("currentRespawnProgress").toInteger();
            if(total>0 && robot.value("connectionState").toInt()==1){
                current=qMin(total,current+qint64(step)*rate);
                revive["currentRespawnProgress"]=current;
                revive["canFreeRespawn"]=current==total;
            }
            setLocalHealth(0);
        }
        if (remaining == step) game["isPaused"] = true;
    }

    void setLocalHealth(int hp){
        auto& robot=packets["RobotStaticStatus"];
        robot["aliveState"]=hp>0?1:2;
        packets["RobotDynamicStatus"]["currentHealth"]=hp;
        auto& global=packets["GlobalUnitStatus"];
        auto values=global.value("robotHealth").toArray();
        const int index=QList<int>{1,3,4,7}.indexOf(robot.value("robotId").toInt()%100);
        if(index>=0 && values.size()==8){
            values[index]=hp;
            global["robotHealth"]=values;
        }
    }

    QString respond(const QString& name, const Fields& f) {
        QString topic;
        Fields result;
        if (name == "MapClickCmd") {
            topic = "MapClickInfo";
            result = f;
        } else if (name == "RobotPerformanceSelectionCommand") {
            topic = "RobotPerformanceSelectionSync";
            result = f;
        } else if (name == "SentryCtrlCommand" && f.contains("commandId")) {
            topic = "SentryCtrlResult";
            result = {{"commandId", f["commandId"]}, {"resultCode", 0}};
        } else if (name == "DartCommand" && f.contains("targetId")) {
            topic = "DartSelectTargetStatusSync";
            result = {{"targetId", f["targetId"]}, {"open", f["open"].toBool() ? 2 : 0}};
        } else if (name == "CommonCommand") {
            topic = "RobotDynamicStatus";
            result = packets[topic];
            const int type = f["cmdType"].toInt();
            if(type==3 || type==4){
                auto& revive=packets["RobotRespawnStatus"];
                if(!revive.value("isPendingRespawn").toBool() ||
                   !revive.value(type==3?"canFreeRespawn":"canPayForRespawn").toBool()) return {};
                int maxHp=packets["RobotStaticStatus"].value("maxHealth").toInt();
                if(maxHp<=0) return {};
                if(type==4){
                    auto& logistics=packets["GlobalLogisticsStatus"];
                    auto balance=logistics.value("remainingEconomy").toInteger(-1);
                    auto cost=revive.value("goldCostForRespawn").toInteger(-1);
                    if(cost<0 || balance<cost) return {};
                    logistics["remainingEconomy"]=balance-cost;
                }
                revive["isPendingRespawn"]=false;
                revive["canFreeRespawn"]=false;
                revive["canPayForRespawn"]=false;
                setLocalHealth(type==3?qMax(1,maxHp/10):maxHp);
                return "RobotRespawnStatus";
            }
            if (type == 1 || type == 2)
                result["remainingAmmo"] = qMin<qint64>(4294967295LL, result.value("remainingAmmo").toInteger() + f["param"].toInteger());
            else if (type == 6) result["currentHealth"] = packets["RobotStaticStatus"].value("maxHealth");
            else return {};
        } else if (name == "AssemblyCommand" && f.contains("operation")) {
            topic = "TechCoreMotionStateSync";
            result = packets[topic];
            result["basicState"] = f["operation"].toInt() == 2 ? 1 : 2;
        } else if (name == "RuneActivateCommand" && f["activate"].toInt() == 1) {
            topic = "RuneStatusSync";
            result = packets[topic];
            result["runeStatus"] = 2;
        } else return {};
        if (!valid(topic, result)) return {};
        packets[topic] = result;
        return topic;
    }
};
}
