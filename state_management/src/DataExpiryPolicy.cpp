// 用途：根据最后一次有效接收时间判断字段是否过期。
// 开发说明：修改行为时同步检查模块测试和公共契约。
#include "terminal/state_management/DataExpiryPolicy.h"

namespace terminal::state_management {
DataExpiryPolicy::DataExpiryPolicy(Milliseconds timeout) : timeout_(timeout) {}

bool DataExpiryPolicy::hasExpired(const FieldSourceAndValidity& validity, MonotonicTimePoint now) const {
    return validity.freshness == DataFreshness::Fresh && validity.lastValidReceivedAt
        && now - *validity.lastValidReceivedAt >= timeout_;
}
}
