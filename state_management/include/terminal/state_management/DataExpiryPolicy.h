// 用途：根据最后一次有效接收时间判断字段是否过期。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/FieldValidityTypes.h"

namespace terminal::state_management {
class DataExpiryPolicy {
public:
    explicit DataExpiryPolicy(Milliseconds timeout);
    bool hasExpired(const FieldSourceAndValidity& validity, MonotonicTimePoint now) const;
private:
    Milliseconds timeout_;
};
}
