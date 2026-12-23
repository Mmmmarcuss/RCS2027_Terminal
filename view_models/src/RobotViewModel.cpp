// 用途：将每个业务字段投影成显示值和有效性文字。
// 开发说明：保留位不参与展示，布尔值缺失和明确的 false 分开显示。
#include "terminal/view_models/RobotViewModel.h"
#include <type_traits>

namespace terminal::view_models {
namespace {
template<class T>
QVariantMap displayField(const FieldState<T>& field) {
    const auto freshness = field.sourceAndValidity.freshness;
    if (!field.value || freshness == DataFreshness::Unknown)
        return {{"valueText", QStringLiteral("--")}, {"statusText", QStringLiteral("未收到")}};

    QString valueText;
    if constexpr (std::is_same_v<T, bool>)
        valueText = *field.value ? QStringLiteral("是") : QStringLiteral("否");
    else if constexpr (std::is_floating_point_v<T>)
        valueText = QString::number(*field.value, 'g', 7);
    else
        valueText = QString::number(*field.value);

    return {{"valueText", valueText},
            {"statusText", freshness == DataFreshness::Fresh ? QStringLiteral("有效") :
                freshness == DataFreshness::Degraded ? QStringLiteral("延迟") :
                freshness == DataFreshness::Expired ? QStringLiteral("已失效") : QStringLiteral("已过期")}};
}
}

RobotViewModel::RobotViewModel() {
    updateFromSnapshot({});
}

void RobotViewModel::updateFromSnapshot(const RobotDynamicSnapshot& robotSnapshot) {
    const QVariantMap newFields{
        {"currentHealth", displayField(robotSnapshot.currentHealth)},
        {"currentHeat", displayField(robotSnapshot.currentHeat)},
        {"lastProjectileFireRate", displayField(robotSnapshot.lastProjectileFireRate)},
        {"currentBufferEnergy", displayField(robotSnapshot.currentBufferEnergy)},
        {"currentExperience", displayField(robotSnapshot.currentExperience)},
        {"experienceForUpgrade", displayField(robotSnapshot.experienceForUpgrade)},
        {"totalProjectilesFired", displayField(robotSnapshot.totalProjectilesFired)},
        {"remainingAmmo", displayField(robotSnapshot.remainingAmmo)},
        {"isOutOfCombat", displayField(robotSnapshot.isOutOfCombat)},
        {"outOfCombatCountdown", displayField(robotSnapshot.outOfCombatCountdown)},
        {"canRemoteHeal", displayField(robotSnapshot.canRemoteHeal)},
        {"canRemoteAmmo", displayField(robotSnapshot.canRemoteAmmo)}
    };
    if (newFields == dynamicFields_) return;
    dynamicFields_ = newFields;
    const auto health = dynamicFields_.value("currentHealth").toMap();
    const auto newHealthText = health.value("valueText").toString();
    const auto newStatusText = health.value("statusText").toString();
    if (healthText_ != newHealthText) {
        healthText_ = newHealthText;
        emit healthTextChanged();
    }
    if (healthDataStatusText_ != newStatusText) {
        healthDataStatusText_ = newStatusText;
        emit healthDataStatusTextChanged();
    }
    emit dynamicFieldsChanged();
}
}
