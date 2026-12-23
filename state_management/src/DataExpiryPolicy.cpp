// 用途：根据最后一次有效接收时间判断字段是否过期。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/state_management/DataExpiryPolicy.h"

namespace terminal::state_management {
DataExpiryPolicy::DataExpiryPolicy(Milliseconds timeout) : timeout_(timeout) {}

DataFreshness DataExpiryPolicy::level(const FieldSourceAndValidity& v, MonotonicTimePoint now) const {
    if (!v.lastValidReceivedAt || v.freshness == DataFreshness::Expired) return v.freshness;
    const auto age = now - *v.lastValidReceivedAt;
    if (graded_ && age >= timeout_ * 2) return DataFreshness::Expired;
    if (age >= timeout_) return DataFreshness::Stale;
    if (graded_ && age >= timeout_ * 3 / 5) return DataFreshness::Degraded;
    return DataFreshness::Fresh;
}
bool DataExpiryPolicy::hasExpired(const FieldSourceAndValidity& validity, MonotonicTimePoint now) const {
    return validity.lastValidReceivedAt
        && now - *validity.lastValidReceivedAt >= timeout_;
}
}
