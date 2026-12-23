// 用途：根据最后一次有效接收时间判断字段是否过期。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/FieldValidityTypes.h"

namespace terminal::state_management {
class DataExpiryPolicy {
public:
    explicit DataExpiryPolicy(Milliseconds timeout);
    // 单参数构造保留原有单阈值测试；运行时使用分级策略。
    static DataExpiryPolicy graded(Milliseconds stale) {
        DataExpiryPolicy policy(stale);
        policy.graded_=true;
        return policy;
    }
    DataFreshness level(const FieldSourceAndValidity& validity, MonotonicTimePoint now) const;
    bool hasExpired(const FieldSourceAndValidity& validity, MonotonicTimePoint now) const;
private:
    Milliseconds timeout_;
    bool graded_ = false;
};
}
