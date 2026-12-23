// 用途：提供命令行回归与图形联调共享的 23 种样本。
// 开发说明：默认值为测试数据，不能据此推断比赛初值。
#pragma once
#include "robomaster2027.qpb.h"

namespace simulation {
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
        sample.setBaseHealth(1);
        sample.setBaseStatus(1);
        sample.setBaseShield(1);
        sample.setOutpostRHealth(1);
        sample.setOutpostRStatus(1);
        sample.setEnemyBaseHealth(1);
        sample.setEnemyBaseStatus(1);
        sample.setEnemyBaseShield(1);
        sample.setOutpostBHealth(1);
        sample.setOutpostBStatus(1);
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
        sample.setMechanismId(QtProtobuf::uint32List(1, 1));
        sample.setMechanismTimeSec(QtProtobuf::int32List(1, 1));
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
        RobotPathPlanInfo sample;
        sample.setIntention(1);
        sample.setStartPosX(1);
        sample.setStartPosY(1);
        sample.setOffsetX(QtProtobuf::int32List(49, 1));
        sample.setOffsetY(QtProtobuf::int32List(49, 1));
        sample.setSenderId(1);
        visit("RobotPathPlanInfo", sample);
    }
    {
        MapClickInfo sample;
        sample.setIsSendAll(1);
        sample.setRobotId(QByteArray::fromHex("01070000000000"));
        sample.setMode(1);
        sample.setEnemyId(1);
        sample.setAscii(1);
        sample.setType(1);
        sample.setMapX(1.5f);
        sample.setMapY(1.5f);
        visit("MapClickInfo", sample);
    }
    {
        RadarInfoToClient sample;
        sample.setRadarSingleRobotInfo(QtProtobuf::uint32List(24, 1));
        visit("RadarInfoToClient", sample);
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
