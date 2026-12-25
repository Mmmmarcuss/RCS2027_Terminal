// 用途：合并可用的直接定位和模拟雷达，保留标记语义，按阵营解释建筑状态。
// 开发说明：未知位置不生成图标，未知血量不显示为零。朝向表示测速模块的方向。
#include "terminal/view_models/MapViewModel.h"
#include <QPointF>
#include <QtMath>
#include <QMap>

namespace terminal::view_models {
namespace {
template<class T> bool visible(const FieldState<T>& field) {
    const auto freshness=field.sourceAndValidity.freshness;
    return field.value && (freshness==DataFreshness::Fresh || freshness==DataFreshness::Degraded);
}
QString teamName(bool blue) { return blue ? "蓝" : "红"; }
QString robotName(uint id) { return teamName(id>=100) + QString::number(id%100); }
QString markName(const MapMarkIntent& mark) {
    switch (mark.mode) {
    case 1: return "攻击";
    case 2: return "防御";
    case 3: return "警戒";
    default: return QString(QChar(char16_t(mark.ascii)));
    }
}
}
void MapViewModel::configure(RobotId robot, MapRole role, MapCalibration calibration) {
    boundId_=robot.value;
    role_=role;
    calibration_=calibration;
    setFlipped(boundId_>=100);
    updateGlobalStatus({},{});
}
void MapViewModel::setFlipped(bool value) {
    if (flipped_==value) return;
    flipped_=value;
    emit flippedChanged();
}
void MapViewModel::updateFromSnapshot(const StateSnapshot& snapshot) {
    QMap<uint,QVariantMap> byId;
    auto add = [&](uint id, QPointF point, bool radar, bool highlighted, bool degraded) -> QVariantMap& {
        auto& row=byId[id];
        row={{"robotId",id},{"number",id%100},{"blue",id>=100},{"self",id==boundId_},
             {"point",point},{"radar",radar},{"highlighted",highlighted},{"degraded",degraded}};
        return row;
    };
    if (snapshot.map.radar) {
        for (const auto& item:snapshot.map.radar->value)
            if (item.highlight!=2 && arena::isRobot(item.robotId.value))
                add(item.robotId.value,{item.position.x,item.position.y},true,item.highlight==1,false);
    }
    // 同一个编号只画一次，直接定位优先。朝向单独检查时效。
    for (const auto& item:snapshot.robotPositions) {
        if (!visible(item.position)) continue;
        const auto& p=*item.position.value;
        auto& row=add(item.robotId.value,{p.xMeters,p.yMeters},false,false,
                      item.position.sourceAndValidity.freshness==DataFreshness::Degraded);
        if (visible(item.yawRadians)) {
            const auto angle=qRadiansToDegrees(*item.yawRadians.value);
            row["heading"]=std::remainder(calibration_.northOffsetDegrees +
                (calibration_.yawClockwise ? angle : -angle),360.0);
        }
    }
    QVariantList robots,paths,marks;
    for (const auto& robot:byId) robots.append(robot);
    for (const auto& entry:snapshot.map.paths) {
        const auto& path=entry.value;
        QVariantList points;
        for (const auto& p:path.points) points.append(QPointF(p.x,p.y));
        paths.append(QVariantMap{{"sender",robotName(path.sender.value)},{"blue",path.sender.value>=100},
            {"points",points},{"intention",path.intention}});
    }
    for (const auto& entry:snapshot.map.marks) {
        const auto& mark=entry.value;
        QVariantMap row{{"label",markName(mark)},{"mode",mark.mode},{"targetId",mark.enemyId}};
        if (mark.markType==1) row["point"]=QPointF(mark.mapX,mark.mapY);
        else {
            row["label"]=markName(mark)+" · "+robotName(mark.enemyId);
            if (byId.contains(mark.enemyId)) row["point"]=byId.value(mark.enemyId).value("point");
        }
        marks.append(row);
    }
    if (robots!=robots_) { robots_=std::move(robots); emit robotsChanged(); }
    if (paths!=paths_) { paths_=std::move(paths); emit pathsChanged(); }
    if (marks!=marks_) { marks_=std::move(marks); emit marksChanged(); }
}

void MapViewModel::updateGlobalStatus(const QVariantMap& global, const QVariantList& healthRows,
                                      const QVariantMap& mechanismFields) {
    QVariantMap health;
    for (const auto& item:healthRows) {
        const auto row=item.toMap();
        const auto id=row.value("number").toInt()+(row.value("blue").toBool()?100:0);
        if (row.value("hp").toInt()>=0) health[QString::number(id)]=row.value("hp");
    }
    if (health!=health_) { health_=std::move(health); emit healthChanged(); }

    QVariantList structures;
    const bool blueSide=boundId_>=100;
    // 通信协议 2.2.6，第 3～6 项的正负表示推进方，不能把负数当成已过期。
    QStringList mechanisms;
    const auto ids=mechanismFields.value("mechanismId").toList();
    const auto times=mechanismFields.value("mechanismTimeSec").toList();
    const QStringList labels={"",teamName(blueSide)+"方堡垒",teamName(!blueSide)+"方堡垒",
                              "红方前哨","蓝方前哨","红方基地","蓝方基地"};
    if (ids.size()==times.size()) {
        for (qsizetype i=0;i<ids.size();++i) {
            const int id=ids.at(i).toInt();
            if (id<=0 || id>=labels.size()) continue;
            const auto seconds=times.at(i).toLongLong();
            const auto direction=id<3 ? (id==1 ? "敌方激活" : "己方激活") :
                seconds>0 ? "己方推进" : seconds<0 ? "敌方推进" : "无变化";
            mechanisms.append(labels.at(id)+" · "+direction+"  "+QString::number(id<3?seconds:qAbs(seconds))+" s");
        }
    }
    if (mechanisms!=mechanisms_) { mechanisms_=std::move(mechanisms); emit mechanismsChanged(); }
    for (bool base:{true,false}) {
        for (bool blue:{false,true}) {
            const bool ally=blue==blueSide;
            // 基地按敌我区分，前哨站的 R/B 是开局地理位置，不随操作手切换。
            const QString prefix=base ? (ally?"base":"enemyBase") : (blue?"outpostB":"outpostR");
            const auto hp=global.value(prefix+"Health");
            const int state=global.value(prefix+"Status",-1).toInt();
            const int shield=global.value(prefix+"Shield",-1).toInt();
            QString info="状态未知";
            if (base) {
                if (state==0) info="100% 防御";
                if (state==1) info="护甲未展开";
                if (state==2) info="护甲展开";
                if (shield==1) info+=" · "+teamName(blue)+"控";
                if (shield==2) info+=" · "+teamName(!blue)+"暂控";
            } else if (state>=1 && state<=4) {
                info=teamName(state<=2?blueSide:!blueSide)+(state==1 || state==4 ? "方控制" : "方暂控");
            }
            if (hp.isValid() && hp.toLongLong()==0) info="已摧毁";
            const QPointF red=base ? QPointF(2.411,7.5) : QPointF(10.976,3.6);
            const QPointF point=blue ? QPointF(arena::width-red.x(),arena::height-red.y()) : red;
            structures.append(QVariantMap{{"label",teamName(blue)+(base?"方基地":"方前哨")},
                {"blue",blue},{"point",point},{"hp",hp.isValid()?hp.toString():QString("—")},{"info",info}});
        }
    }
    if (structures!=structures_) { structures_=std::move(structures); emit structuresChanged(); }
}
}
