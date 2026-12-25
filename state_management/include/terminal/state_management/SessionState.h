// 用途：按消息来源保存本局字段，提供手动复活资格和全队血量查询。
// 开发说明：时间使用单调毫秒，规则参考值与服务器原值分别保存。
#pragma once
#include <QJsonObject>
#include <QJsonArray>
#include <QMap>
#include <QVariant>
#include <cmath>

namespace terminal::state_management {
// 2027 超级对抗赛 V1.0.0 表5-15至5-18。重装阶段3包含已安装42mm。
inline QVariantMap ruleAttributes(int number,int level,int chassis,int shooter,int assembly=-1) {
    QVariantMap result;
    if(number==1 && assembly>=0 && assembly<=3){
        constexpr int hp[]={400,450,500,600};
        result={{"maxHealth",hp[assembly]},{"power",50}};
        if(assembly==3) result.insert(QVariantMap{{"heat",300},{"cooling",100},{"speed",16.5}});
    }
    if((number!=3 && number!=4)||level<1||level>10) return result;
    constexpr int xp[]={0,550,1100,1650,2200,2750,3300,3850,4400,5000};
    constexpr int hp[][10]={{200,225,250,275,300,325,350,375,400,400},{150,175,200,225,250,275,300,325,350,400}};
    constexpr int power[][10]={{45,50,55,60,65,70,75,80,90,100},{60,65,70,75,80,85,90,95,100,100}};
    constexpr int heat[][10]={{40,48,56,64,72,80,88,96,104,120},{170,180,190,200,210,220,230,240,250,260}};
    constexpr int cooling[][10]={{12,14,16,18,20,22,24,26,28,30},{5,7,9,11,12,13,14,16,18,20}};
    int i=level-1;
    result["experience"]=xp[i];
    if(chassis==1||chassis==2){
        result["maxHealth"]=hp[chassis-1][i];
        result["power"]=power[chassis-1][i];
    }
    if(shooter==1||shooter==2){
        result["heat"]=heat[shooter-1][i];
        result["cooling"]=cooling[shooter-1][i];
    }
    return result;
}

class SessionState {
    struct Field { QJsonValue value; qint64 expires; };
    QMap<QString,QMap<QString,Field>> groups_;
    QMap<int,int> estimatedFinish_;
    int round_=-1;
public:
    QVariantList events;
    QJsonValue read(QString topic,QString key,qint64 now) const {
        auto group=groups_.constFind(topic);
        if(group!=groups_.cend()){
            auto f=group->constFind(key);
            if(f!=group->cend() && f->expires>now) return f->value;
        }
        return QJsonValue::Undefined;
    }
    QVariantMap snapshot(qint64 now) const {
        QVariantMap out;
        for(auto g=groups_.cbegin();g!=groups_.cend();++g){
            QVariantMap fields;
            for(auto f=g->cbegin();f!=g->cend();++f)
                if(f->expires>now) fields[f.key()]=f->value.toVariant();
            if(!fields.empty()) out[g.key()]=fields;
        }
        return out;
    }
    bool canRevive(bool paid,qint64 now) const {
        return read("RobotRespawnStatus","isPendingRespawn",now).toBool()
            && read("RobotRespawnStatus",paid?"canPayForRespawn":"canFreeRespawn",now).toBool();
    }
    void apply(QString topic,QJsonObject data,int bound,qint64 now){
        if(topic=="GameStatus"){
            int r=data["currentRound"].toInt(-1);
            if(r>=0 && round_>=0 && round_!=r) *this={};
            if(r>=0) round_=r;
            if(data.contains("currentStage") && data["currentStage"]!=read(topic,"currentStage",now)){
                estimatedFinish_.clear();
                groups_.remove(topic);
            }
        }
        if(topic=="Event"||topic=="MapClickInfo"||topic=="PenaltyInfo"||topic=="SentryCtrlResult"){
            events.append(QVariantMap{{"topic",topic},{"fields",data.toVariantMap()},{"timeMs",now}});
            if(events.size()>128) events.removeFirst();
        }
        if(topic=="GlobalUnitStatus" && data.contains("robotHealth")){
            auto hp=data["robotHealth"].toArray();
            auto old=read(topic,"robotHealth",now).toArray();
            bool valid=hp.size()==8;
            for(auto v:hp) valid &= v.toInteger(-1)>=0;
            if(!valid) data.remove("robotHealth");
            else {
                int t=read("GameStatus","stageCountdownSec",now).toInt(-1);
                for(int i=4;i<8;++i){
                    if(hp.at(i).toInteger()>0 || old.size()!=8) estimatedFinish_.remove(i);
                    else if(old.at(i).toInteger()>0 && t>=0 && t<=420 &&
                            read("GameStatus","currentStage",now).toInt()==4)
                        estimatedFinish_[i]=t-10-(425-t)/10;
                }
            }
        }
        if(topic=="RobotStaticStatus" || topic=="Buff" || topic=="RobotPosition"){
            int id=data["robotId"].toInt(bound);
            if(id!=bound) topic+=QString("/%1").arg(id);
        }
        if(topic=="RobotRespawnStatus" || topic=="TechCoreMotionStateSync" || topic=="GlobalSpecialMechanism")
            groups_.remove(topic);
        const int ttl=topic=="RobotDynamicStatus"?500:topic=="GameStatus"?1000:3000;
        for(auto it=data.begin();it!=data.end();++it)
            groups_[topic][it.key()]={it.value(),now+ttl};
    }
    QVariantList healthRows(int bound,qint64 now) const {
        QVariantList rows;
        auto hp=read("GlobalUnitStatus","robotHealth",now).toArray();
        int t=read("GameStatus","stageCountdownSec",now).toInt(-1);
        constexpr int numbers[]={1,3,4,7};
        for(int i=0;i<8;++i){
            int number=numbers[i%4];
            bool self=i<4 && number==bound%100;
            auto value=hp.size()==8?hp.at(i):QJsonValue(QJsonValue::Undefined);
            auto local=read("RobotDynamicStatus","currentHealth",now);
            if(self && local.isDouble()) value=local;
            int eta=t-estimatedFinish_.value(i,t);
            rows.append(QVariantMap{{"number",number},{"self",self},{"ally",i<4},
                {"blue",(bound>=100)==(i<4)},{"hp",value.toInt(-1)},
                {"estimate",value.toInt(-1)==0 && t>=0 && eta>0?eta:-1}});
        }
        return rows;
    }
};
}
