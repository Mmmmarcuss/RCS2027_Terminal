// 用途：提供命令行回归与图形联调共享的 23 种样本。
// 开发说明：默认值为测试数据，不能据此推断比赛初值。
#pragma once
#include "robomaster2027.qpb.h"
#include <cmath>

namespace simulation {
// 地图联调使用同一组米制点生成定位、模拟雷达和路线。地形不参与碰撞判定。
inline RobotPosition movingPosition(double seconds, unsigned robotId) {
    const double t=seconds/4;
    const bool blue=robotId>=100;
    RobotPosition packet;
    packet.setRobotId(robotId);
    packet.setX(float((blue ? 19 : 9) + 3 * std::sin(t)));
    packet.setY(float(7.5 + 3 * std::cos(t)));
    packet.setYaw(float(std::fmod(90 + t*180/3.14159265,360.0)));
    return packet;
}
inline RadarInfoToClient radarFrame(double seconds, bool blue) {
    // 暂用 8 组三元组模拟，单位厘米，顺序为敌方 1/3/4/7、己方 1/3/4/7。
    constexpr int xs[]={2180,1870,2460,1670,430,900,630,1140};
    constexpr int ys[]={420,1180,930,600,1110,780,310,930};
    QtProtobuf::uint32List values;
    for (int i=0;i<8;++i) {
        int x=xs[i]+int(110*std::sin(seconds/3+i));
        int y=ys[i]+int(95*std::cos(seconds/3+i));
        values.append(blue?2800-x:x);
        values.append(blue?1500-y:y);
        values.append(i==1?1:0);
    }
    RadarInfoToClient packet;
    packet.setRadarSingleRobotInfo(values);
    return packet;
}
inline RobotPathPlanInfo sentryPath(bool blue) {
    RobotPathPlanInfo packet;
    packet.setIntention(3);
    packet.setStartPosX(blue?166:114);
    packet.setStartPosY(blue?57:93);
    QtProtobuf::int32List dx,dy;
    for (int i=1;i<=49;++i) {
        dx.append((blue?-1:1)*i);
        dy.append((blue?-1:1)*int(13*std::sin(i/8.0)-0.62*i));
    }
    packet.setOffsetX(dx);
    packet.setOffsetY(dy);
    packet.setSenderId(blue?107:7);
    return packet;
}
template<class Visitor>
void visitSamples(Visitor visit) {
    {
        GameStatus sample;
        sample.setCurrentRound(1);
        sample.setTotalRounds(1);
        sample.setRedScore(1);
        sample.setBlueScore(1);
        sample.setCurrentStage(1);
        sample.setStageCountdownSec(420);
        sample.setStageElapsedSec(0);
        sample.setIsPaused(true);
        sample.setGameResult(255);
        sample.setEndReason(255);
        visit("GameStatus", sample);
    }
    {
        GlobalUnitStatus sample;
        sample.setBaseHealth(9200);
        sample.setBaseStatus(1);
        sample.setBaseShield(1);
        sample.setOutpostRHealth(860);
        sample.setOutpostRStatus(1);
        sample.setEnemyBaseHealth(8300);
        sample.setEnemyBaseStatus(1);
        sample.setEnemyBaseShield(1);
        sample.setOutpostBHealth(640);
        sample.setOutpostBStatus(4);
        sample.setRobotHealth(QtProtobuf::uint32List{400,200,200,300,400,200,200,300});
        sample.setRobotBullets(QtProtobuf::int32List(1, 1));
        sample.setTotalDamageAlly(1);
        sample.setTotalDamageEnemy(1);
        sample.setTotalCPAlly(1);
        sample.setTotalCPEnemy(1);
        visit("GlobalUnitStatus", sample);
    }
    {
        GlobalLogisticsStatus sample;
        sample.setRemainingEconomy(1);
        sample.setTotalEconomyObtained(1);
        sample.setTechLevel(1);
        sample.setEncryptionLevel(1);
        visit("GlobalLogisticsStatus", sample);
    }
    {
        GlobalSpecialMechanism sample;
        sample.setMechanismId(QtProtobuf::uint32List{1,3});
        sample.setMechanismTimeSec(QtProtobuf::int32List{18,-4});
        visit("GlobalSpecialMechanism", sample);
    }
    {
        Event sample;
        sample.setEventId(1);
        sample.setParam(QStringLiteral("sample"));
        visit("Event", sample);
    }
    {
        RobotInjuryStat sample;
        sample.setTotalDamage(1);
        sample.setCollisionDamage(1);
        sample.setSmallProjectileDamage(1);
        sample.setLargeProjectileDamage(1);
        sample.setDartSplashDamage(1);
        sample.setModuleOfflineDamage(1);
        sample.setOfflineDamage(1);
        sample.setPenaltyDamage(1);
        sample.setServerKillDamage(1);
        sample.setKillerId(1);
        visit("RobotInjuryStat", sample);
    }
    {
        RobotRespawnStatus sample;
        sample.setIsPendingRespawn(false);
        sample.setTotalRespawnProgress(1);
        sample.setCurrentRespawnProgress(1);
        sample.setCanFreeRespawn(false);
        sample.setGoldCostForRespawn(1);
        sample.setCanPayForRespawn(true);
        visit("RobotRespawnStatus", sample);
    }
    {
        RobotStaticStatus sample;
        sample.setConnectionState(1);
        sample.setFieldState(1);
        sample.setAliveState(1);
        sample.setRobotId(3);
        sample.setRobotType(1);
        sample.setPerformanceSystemShooter(1);
        sample.setPerformanceSystemChassis(1);
        sample.setLevel(1);
        sample.setMaxHealth(300);
        sample.setMaxHeat(240);
        sample.setHeatCooldownRate(1.5f);
        sample.setMaxPower(1);
        sample.setMaxBufferEnergy(1);
        sample.setMaxChassisEnergy(1);
        visit("RobotStaticStatus", sample);
    }
    {
        RobotModuleStatus sample;
        sample.setPowerManager(1);
        sample.setRfid(1);
        sample.setLightStrip(1);
        sample.setSmallShooter(1);
        sample.setBigShooter(1);
        sample.setUwb(1);
        sample.setArmor(1);
        sample.setVideoTransmission(1);
        sample.setCapacitor(1);
        sample.setMainController(1);
        sample.setModular42mm(1);
        visit("RobotModuleStatus", sample);
    }
    {
        RobotPosition sample;
        sample.setX(1.5f);
        sample.setY(1.5f);
        sample.setZ(1.5f);
        sample.setYaw(1.5f);
        sample.setRobotId(3);
        visit("RobotPosition", sample);
    }
    {
        Buff sample;
        sample.setRobotId(3);
        sample.setBuffType(1);
        sample.setBuffLevel(1);
        sample.setBuffMaxTime(1);
        sample.setBuffLeftTime(1);
        visit("Buff", sample);
    }
    {
        PenaltyInfo sample;
        sample.setPenaltyType(1);
        sample.setPenaltyEffectSec(1);
        sample.setTotalPenaltyNum(1);
        visit("PenaltyInfo", sample);
    }
    {
        visit("RobotPathPlanInfo", sentryPath(false));
    }
    {
        MapClickInfo sample;
        sample.setIsSendAll(2);
        sample.setRobotId(QByteArray::fromHex("00000000000000"));
        sample.setMode(1);
        sample.setEnemyId(0);
        sample.setAscii(0);
        sample.setType(1);
        sample.setMapX(16.5f);
        sample.setMapY(8.8f);
        visit("MapClickInfo", sample);
    }
    {
        visit("RadarInfoToClient", radarFrame(0,false));
    }
    {
        CustomByteBlock sample;
        sample.setData(QByteArray::fromHex("01070000000000"));
        visit("CustomByteBlock", sample);
    }
    {
        TechCoreMotionStateSync sample;
        sample.setMaximumDifficultyLevel(1);
        sample.setBasicState(1);
        sample.setPutinState(1);
        sample.setMoveState(1);
        sample.setRotateState(1);
        sample.setEnemyCoreStatus(1);
        sample.setRemainTimeAll(1);
        sample.setRemainTimeStep(1);
        visit("TechCoreMotionStateSync", sample);
    }
    {
        RobotPerformanceSelectionSync sample;
        sample.setShooter(1);
        sample.setChassis(1);
        sample.setSentryControl(1);
        visit("RobotPerformanceSelectionSync", sample);
    }
    {
        RuneStatusSync sample;
        sample.setRuneStatus(1);
        sample.setActivatedArms(1);
        sample.setAverageRings(1.5f);
        visit("RuneStatusSync", sample);
    }
    {
        SentryStatusSync sample;
        sample.setPostureId(1);
        sample.setIsWeakened(true);
        sample.setIsPowered(true);
        visit("SentryStatusSync", sample);
    }
    {
        DartSelectTargetStatusSync sample;
        sample.setTargetId(1);
        sample.setOpen(1);
        visit("DartSelectTargetStatusSync", sample);
    }
    {
        SentryCtrlResult sample;
        sample.setCommandId(1);
        sample.setResultCode(0);
        visit("SentryCtrlResult", sample);
    }
    {
        RobotDynamicStatus sample;
        sample.setCurrentHealth(300);
        sample.setCurrentHeat(0);
        sample.setRemainingAmmo(120);
        sample.setIsOutOfCombat(false);
        sample.setCurrentBufferEnergy(50);
        sample.setCurrentExperience(0);
        sample.setExperienceForUpgrade(100);
        sample.setLastProjectileFireRate(0);
        sample.setReserved(0);
        sample.setTotalProjectilesFired(0);
        sample.setOutOfCombatCountdown(0);
        sample.setCanRemoteHeal(true);
        sample.setCanRemoteAmmo(true);
        visit("RobotDynamicStatus", sample);
    }
}
}
