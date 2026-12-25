// 字段合并与时效迁移。区分收到同值和需要通知界面的变化。
#pragma once
#include "DataExpiryPolicy.h"
#include "terminal/StateTypes.h"
#include <cmath>
#include <type_traits>
namespace terminal::state_management {
struct FieldChanges {
    bool valueChanged = false;
    bool freshnessChanged = false;
    bool visible() const { return valueChanged || freshnessChanged; }
};
inline bool sameValue(const CartesianPosition& a, const CartesianPosition& b) {
    return a.xMeters==b.xMeters && a.yMeters==b.yMeters && a.zMeters==b.zMeters;
}
template<class T> bool sameValue(const T& a,const T& b) { return a==b; }

template<class T>
bool mergeField(FieldState<T>& field, const std::optional<T>& value,
                const DataSourceInfo& source, FieldChanges& changes) {
    if (!value || !source.receivedAt) return false;
    if constexpr (std::is_floating_point_v<T>) {
        if (!std::isfinite(*value)) return false;
    }
    if constexpr (std::is_same_v<T,CartesianPosition>) {
        if (!std::isfinite(value->xMeters) || !std::isfinite(value->yMeters)
            || (value->zMeters && !std::isfinite(*value->zMeters))) return false;
    }
    auto& v = field.sourceAndValidity;
    if (v.lastValidReceivedAt && (source.sessionGeneration < v.sourceInfo.sessionGeneration ||
        (source.sessionGeneration == v.sourceInfo.sessionGeneration &&
         *source.receivedAt < *v.lastValidReceivedAt))) return false;
    changes.valueChanged |= !field.value || !sameValue(*field.value,*value);
    changes.freshnessChanged |= v.freshness != DataFreshness::Fresh;
    field.value=value;
    v.sourceInfo=source;
    v.lastValidReceivedAt=source.receivedAt;
    v.freshness=DataFreshness::Fresh;
    v.lastError.reset();
    return true;
}
template<class T>
bool refreshAge(FieldState<T>& field,const DataExpiryPolicy& policy,MonotonicTimePoint now,bool offline) {
    if (!field.value) return false;
    auto& v=field.sourceAndValidity;
    auto next=offline ? DataFreshness::Expired : policy.level(v,now);
    if (next==v.freshness) return false;
    v.freshness=next;
    return true;
}
}
