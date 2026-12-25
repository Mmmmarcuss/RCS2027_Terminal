// 用途：离线检查地图标定、收发协议、数据来源优先级以及换局和掉线清理。
// 开发说明：用明确的时间点和手写坐标检查边界，不依赖模拟器内置样本。
#include "AppConfigLoader.h"
#include "terminal/view_models/MapCoordinateTransform.h"
#include "terminal/view_models/MapViewModel.h"
#include "terminal/protocol/ProtocolCodec.h"
#include "terminal/protocol/MqttTopicRegistry.h"
#include "terminal/state_management/StateUpdateDispatcher.h"
#include "robomaster2027.qpb.h"
#include <QCoreApplication>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <limits>
#include <QProtobufSerializer>
#include <QTemporaryFile>

using namespace terminal;
using namespace terminal::state_management;
using namespace terminal::view_models;
using namespace std::chrono_literals;

namespace {
#define CHECK(expr) do { if (!(expr)) { qCritical() << __LINE__ << #expr; return false; } } while (false)

bool coordinates() {
    MapCoordinateTransform transform;
    const auto field=transform.fieldRect({560,400},1,{});
    CHECK(field==QRectF(0,50,560,300));
    CHECK(transform.fieldToScreen({0,0},field,false)==QPointF(0,350));
    CHECK(transform.fieldToScreen({28,15},field,false)==QPointF(560,50));
    CHECK(transform.fieldToScreen({0,0},field,true)==QPointF(560,50));
    CHECK(transform.fieldToScreen({28,15},field,true)==QPointF(0,350));
    CHECK(transform.screenToField({280,200},field,false)==QPointF(14,7.5));
    CHECK(transform.screenToField({120,20},field,true)==QPointF(-1,-1));
    CHECK(transform.screenToField({0,0},{},false)==QPointF(-1,-1));
    CHECK(transform.fieldRect({0,400},1,{}).isEmpty());
    CHECK(transform.fieldRect({560,300},2,{5000,-4000})==QRectF(0,-300,1120,600));
    for (auto size : {QSizeF(680,550),QSizeF(1920,1080),QSizeF(1145,362),QSizeF(320,171.43)}) {
        for (double zoom:{1.,1.25,2.,4.}) {
            const auto rect=transform.fieldRect(size,zoom,{101,-53});
            CHECK(qAbs(rect.width()/rect.height()-28./15)<1e-8);
            for (bool flip : {true,false}) {
                for (int i=0;i<=28;++i) for (int j=0;j<=15;++j) {
                    const QPointF input(i,j);
                    const auto screen=transform.fieldToScreen(input,rect,flip);
                    const auto output=transform.screenToField(screen,rect,flip);
                    CHECK((output-input).manhattanLength()<1e-9);
                }
            }
        }
    }
    return true;
}

bool configuration() {
    QFile sample(":/config/run_profiles/simulation.example.json");
    CHECK(sample.open(QIODevice::ReadOnly));
    auto fields=QJsonDocument::fromJson(sample.readAll()).object();
    auto load=[&](QJsonObject map) {
        QTemporaryFile file;
        fields["map"]=map;
        const auto contents=QJsonDocument(fields).toJson();
        if (!file.open() || file.write(contents)!=contents.size())
            return OperationResult<app::AppConfig>::failure({OperationErrorCode::IoError,"Temporary test file"});
        file.close();
        return app::AppConfigLoader::load(file.fileName());
    };
    CHECK(!load({{"role","invalid"}}).ok());
    CHECK(!load({{"yawClockwise",1}}).ok());
    CHECK(!load({{"markMetersPerUnit",0}}).ok());
    CHECK(load({{"role","semiAutomatic"}}).value().mapRole==MapRole::SemiAutomatic);
    fields["mode"]="competition";
    fields["mqtt"]=QJsonObject{{"host","192.168.12.1"},{"port",3333},{"clientId","3"}};
    CHECK(load({}).value().mapRole==MapRole::Observer);
    return true;
}

struct TestData {
    protocol::ProtocolCodec codec;
    ReceivedMqttMessage packet;
    MonotonicTimePoint start=std::chrono::steady_clock::now();
    TestData() {
        packet.session.boundRobotId={3};
        packet.sourceInfo.sourceRobotId=RobotId{3};
        packet.sourceInfo.receivedAt=start;
        packet.session.sessionGeneration=packet.sourceInfo.sessionGeneration=6;
        packet.sourceInfo.sourceKind=DataSourceKind::Simulator;
    }
    template<class T> auto decode(const char* name,const T& data) {
        packet.topic=protocol::MqttTopicRegistry::wireTopic(name,packet.session.runMode==RunMode::Simulation);
        QProtobufSerializer serializer;
        const auto bytes=data.serialize(&serializer);
        packet.payload.assign(bytes.begin(),bytes.end());
        return codec.decode(packet);
    }
};
bool protocolAndRoles() {
    TestData d;
    RobotPosition p;
    p.setX(0);
    auto result=d.decode("RobotPosition",p);
    CHECK(result.ok() && result.value().stateUpdates.empty() && !result.value().fieldErrors.empty());
    p.setY(0);
    result=d.decode("RobotPosition",p);
    auto position=std::get<RobotPositionUpdate>(result.value().stateUpdates.front());
    CHECK(position.robotId.value==3 && position.position && !position.position->zMeters && !position.yawRadians);
    p.setX(28.1f);
    CHECK(d.decode("RobotPosition",p).value().stateUpdates.empty());
    p.setX(std::numeric_limits<float>::quiet_NaN());
    CHECK(d.decode("RobotPosition",p).value().stateUpdates.empty());
    p.setX(501); p.setY(901); p.setRobotId(2);
    CHECK(!d.decode("RobotPosition",p).ok());
    MapCalibration calibration;
    calibration.positionMetersPerUnit=calibration.markMetersPerUnit=0.01;
    d.codec.setMapCalibration(calibration);
    p.setRobotId(7); p.setYaw(90);
    result=d.decode("RobotPosition",p);
    position=std::get<RobotPositionUpdate>(result.value().stateUpdates.front());
    CHECK(position.robotId.value==7 && qAbs(position.position->xMeters-5.01)<0.0001);
    CHECK(qAbs(*position.yawRadians-1.5707963)<0.0001);
    GlobalSpecialMechanism special;
    special.setMechanismId(QtProtobuf::uint32List{1,3});
    special.setMechanismTimeSec(QtProtobuf::int32List{4});
    CHECK(!d.decode("GlobalSpecialMechanism",special).ok());

    MapMarkIntent mark;
    mark.mode=1; mark.markType=1; mark.mapX=14; mark.mapY=7.5; mark.robotIds[0]=3;
    CHECK(maySendMark(mark,MapRole::SemiAutomatic,3));
    CHECK(!maySendMark(mark,MapRole::Observer,3));
    mark.robotIds[1]=7;
    CHECK(!maySendMark(mark,MapRole::SemiAutomatic,3));
    CHECK(maySendMark(mark,MapRole::Gunner,3));
    CommandIntent command;
    command.payload=mark;
    auto encoded=d.codec.encode(command);
    CHECK(encoded.ok() && encoded.value().topic=="MapClickCmd");
    QProtobufSerializer binary;
    MapClickCmd actual;
    const auto& payload=encoded.value().payload;
    CHECK(actual.deserialize(&binary,QByteArray(reinterpret_cast<const char*>(payload.data()),payload.size())));
    CHECK(actual.robotId().toHex()=="03070000000000" && actual.mapX()==1400 && actual.mapY()==750);
    // 下行和上行字段编号相同，直接复用这一次编码的字节检查标定是否可逆。
    d.packet.topic=protocol::MqttTopicRegistry::wireTopic("MapClickInfo",true);
    d.packet.payload=payload;
    const auto reply=d.codec.decode(d.packet);
    CHECK(reply.ok());
    const auto echoed=std::get<MapMarkIntent>(std::get<MapUpdate>(reply.value().stateUpdates.at(0)).content);
    CHECK(echoed.mapX==14 && echoed.mapY==7.5 && echoed.robotIds==mark.robotIds);
    mark.robotIds[1]=103;
    CHECK(!maySendMark(mark,MapRole::Gunner,3));
    mark.robotIds[1]=3;
    CHECK(!arena::validMark(mark));
    mark.robotIds={};
    CHECK(!arena::validMark(mark));
    mark.sendScope=2;
    CHECK(maySendMark(mark,MapRole::Gunner,3) && !maySendMark(mark,MapRole::SemiAutomatic,3));
    mark.mode=4;
    for (char c='A';c<='Z';++c) {
        mark.ascii=c;
        CHECK(arena::validMark(mark)==QByteArray("CDEFGHIJKLNOQRSTUVWXYZ").contains(c));
    }
    mark.markType=2; mark.enemyId=101;
    CHECK(!arena::validMark(mark));
    mark.mapX=mark.mapY=0;
    CHECK(maySendMark(mark,MapRole::Gunner,3) && !maySendMark(mark,MapRole::Gunner,103));
    MapClickInfo input;
    input.setIsSendAll(2); input.setType(1); input.setMode(1);
    input.setRobotId(QByteArray(7,0));
    input.setMapX(0);
    CHECK(!d.decode("MapClickInfo",input).ok());
    input.setMapY(0);
    CHECK(d.decode("MapClickInfo",input).ok());
    input.setRobotId(QByteArray(6,0));
    CHECK(!d.decode("MapClickInfo",input).ok());

    RobotPathPlanInfo path;
    path.setIntention(3); path.setSenderId(7);
    path.setStartPosX(140); path.setStartPosY(75);
    QtProtobuf::int32List xs(49,-1),ys(49,1);
    path.setOffsetX(xs); path.setOffsetY(ys);
    auto readPath=[&] {
        const auto decoded=d.decode("RobotPathPlanInfo",path);
        return std::get<PlannedPath>(std::get<MapUpdate>(decoded.value().stateUpdates.at(0)).content);
    };
    CHECK(qAbs(readPath().points.back().x-13.9)<1e-6);
    calibration.pathOffsetsFromPrevious=true;
    d.codec.setMapCalibration(calibration);
    CHECK(qAbs(readPath().points.back().x-9.1)<1e-6);
    path.setSenderId(107);
    CHECK(!d.decode("RobotPathPlanInfo",path).ok());
    path.setSenderId(7); path.setStartPosX(0);
    CHECK(!d.decode("RobotPathPlanInfo",path).ok());
    path.setStartPosX(140);
    xs[0]=128; path.setOffsetX(xs);
    CHECK(!d.decode("RobotPathPlanInfo",path).ok());
    xs.removeLast(); path.setOffsetX(xs);
    CHECK(!d.decode("RobotPathPlanInfo",path).ok());

    RadarInfoToClient radar;
    QtProtobuf::uint32List data(24,0);
    data[0]=2200; data[1]=422; data[2]=1;
    radar.setRadarSingleRobotInfo(data);
    result=d.decode("RadarInfoToClient",radar);
    CHECK(result.ok());
    auto scan=std::get<RadarScan>(std::get<MapUpdate>(result.value().stateUpdates.at(0)).content);
    CHECK(scan[0].robotId.value==101 && scan[4].robotId.value==1 && scan[0].position.x==22);
    data[0]=9999; radar.setRadarSingleRobotInfo(data);
    CHECK(!d.decode("RadarInfoToClient",radar).ok());
    data[2]=2; radar.setRadarSingleRobotInfo(data);
    CHECK(d.decode("RadarInfoToClient",radar).ok());
    data.removeLast(); radar.setRadarSingleRobotInfo(data);
    CHECK(!d.decode("RadarInfoToClient",radar).ok());
    d.packet.session.runMode=RunMode::Competition;
    d.packet.sourceInfo.sourceKind=DataSourceKind::Official;
    result=d.decode("RadarInfoToClient",radar);
    CHECK(result.ok() && result.value().rawPayload==d.packet.payload && result.value().stateUpdates.empty());
    return true;
}

bool stateLifetime() {
    TestData d;
    RobotStateStore robots;
    MatchStateStore match;
    BattlefieldStateStore battlefield;
    StateReader reader(robots,match,battlefield);
    StateUpdateDispatcher dispatcher(robots,match,battlefield,reader);
    MapViewModel vm;
    MapCalibration calibration;
    calibration.yawClockwise=false;
    calibration.northOffsetDegrees=10;
    vm.configure({3},MapRole::Gunner,calibration);
    reader.subscribeChanges(StateCategory::Position,[&](const auto&){vm.updateFromSnapshot(reader.snapshot());});
    dispatcher.configure({3},5000ms);
    dispatcher.setSession(6,true);
    auto source=d.packet.sourceInfo;
    MatchUpdate round;
    round.sourceInfo=source; round.currentRound=1;
    CHECK(dispatcher.apply(round));
    RobotPositionUpdate position;
    position.robotId={3}; position.sourceInfo=source;
    position.position=CartesianPosition{7,4,{}};
    position.yawRadians=1.57079632679;
    CHECK(dispatcher.apply(position));
    RadarScan radar{};
    radar[0]={{3},{15,14},0};
    radar[1]={{101},{22,6},1};
    radar[2]={{104},{21,8},2};
    CHECK(dispatcher.apply(MapUpdate{source,radar}));
    CHECK(vm.robots().size()==2);
    const auto self=vm.robots().at(0).toMap();
    CHECK(self["self"].toBool() && self["point"].toPointF()==QPointF(7,4));
    CHECK(qAbs(self["heading"].toDouble()+80)<0.001);
    MapMarkIntent mark;
    mark.sendScope=1; mark.markType=2; mark.enemyId=101; mark.mode=3;
    for (int i=0;i<40;++i) CHECK(dispatcher.apply(MapUpdate{source,mark}));
    CHECK(vm.marks().size()==32 && vm.marks()[0].toMap().value("point").toPointF()==QPointF(22,6));
    PlannedPath path; path.sender={7};
    CHECK(dispatcher.apply(MapUpdate{source,path}) && dispatcher.apply(MapUpdate{source,path}));
    CHECK(vm.paths().size()==1);
    dispatcher.tick(d.start+3s);
    CHECK(vm.robots().size()==1 && vm.robots()[0].toMap().value("degraded").toBool());
    CHECK(!vm.marks()[0].toMap().contains("point"));
    dispatcher.tick(d.start+5s);
    CHECK(vm.robots().isEmpty() && vm.marks().isEmpty() && vm.paths().size()==1);
    dispatcher.tick(d.start+10s);
    CHECK(vm.paths().isEmpty());
    position.sourceInfo.receivedAt=d.start+11s;
    CHECK(dispatcher.apply(position));
    round.sourceInfo.receivedAt=d.start+12s; round.currentRound=2;
    CHECK(dispatcher.apply(round) && vm.robots().isEmpty());
    CHECK(!dispatcher.apply(position));
    position.sourceInfo.receivedAt=d.start+13s;
    CHECK(dispatcher.apply(position));
    dispatcher.setSession(7,false);
    CHECK(vm.robots().isEmpty() && !dispatcher.apply(position));
    dispatcher.setSession(7,true);
    CHECK(!dispatcher.apply(position));
    vm.configure({103},MapRole::SemiAutomatic,{});
    CHECK(vm.flipped() && vm.selfOnly());
    vm.updateGlobalStatus({{"baseHealth",800},{"enemyBaseHealth",999},{"outpostRHealth",734},
                           {"outpostRStatus",3},{"outpostBStatus",4}}, {});
    CHECK(vm.structures()[0].toMap().value("hp")=="999" && vm.structures()[1].toMap().value("hp")=="800");
    CHECK(vm.structures()[2].toMap().value("hp")=="734");
    CHECK(vm.structures()[2].toMap().value("info")=="红方暂控");
    CHECK(vm.structures()[3].toMap().value("info")=="红方控制");
    return true;
}
}
int main(int argc,char** argv) {
    QCoreApplication application(argc,argv);
    return coordinates() && configuration() && protocolAndRoles() && stateLifetime() ? 0 : 1;
}
