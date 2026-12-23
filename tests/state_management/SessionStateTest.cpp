// 用途：验证状态与规则。开发说明：使用明确毫秒时间，不依赖设备。
#include "../../simulator/referee_system/src/RefereeScenario.h"
#include "terminal/state_management/SessionState.h"
using namespace terminal::state_management;
int main(){
    simulation::RefereeScenario scenario;
    auto& r=scenario.packets["RobotRespawnStatus"];
    scenario.packets["GameStatus"]["isPaused"]=false;
    scenario.packets["GlobalUnitStatus"]["baseHealth"]=10000;
    r["isPendingRespawn"]=true;
    r["currentRespawnProgress"]=0;
    r["totalRespawnProgress"]=2;
    scenario.advance(1);
    if(!scenario.respond("CommonCommand",{{"cmdType",3}}).isEmpty()) return 6;
    scenario.advance(1);
    if(!r.value("canFreeRespawn").toBool() || !r.value("isPendingRespawn").toBool()) return 7;
    if(scenario.respond("CommonCommand",{{"cmdType",3}}).isEmpty() || r.value("isPendingRespawn").toBool()) return 8;
    SessionState s;
    if(ruleAttributes(3,10,2,1)["heat"]!=120 || ruleAttributes(1,0,0,0,3)["maxHealth"]!=600) return 1;
    s.apply("GameStatus",{{"currentStage",4},{"currentRound",1},{"stageCountdownSec",320}},3,0);
    QJsonArray hp{400,200,200,300,400,200,200,300};
    s.apply("GlobalUnitStatus",{{"robotHealth",hp}},3,0);
    s.apply("RobotDynamicStatus",{{"currentHealth",0}},3,1);
    auto row=[&](int i,int ms){return s.healthRows(3,ms).at(i).toMap();};
    if(row(1,2)["hp"]!=0 || row(1,501)["hp"]!=200) return 2;
    hp[4]=0;
    s.apply("GlobalUnitStatus",{{"robotHealth",hp}},3,600);
    s.apply("GlobalUnitStatus",{{"robotHealth",QJsonArray{1}}},3,601);
    if(row(4,602)["estimate"]!=20 || row(4,3600)["hp"]!=-1) return 3;
    s.apply("RobotRespawnStatus",{{"isPendingRespawn",true},{"canFreeRespawn",true}},3,3700);
    if(!s.canRevive(false,3701)||s.canRevive(true,3701)||s.canRevive(false,6700)) return 4;
    for(int i=0;i<140;i++) s.apply("Event",{},3,7000);
    if(s.events.size()!=128) return 5;
    s.apply("GameStatus",{{"currentRound",2}},3,7100);
    return !s.events.empty() || s.snapshot(7100).contains("Event");
}
