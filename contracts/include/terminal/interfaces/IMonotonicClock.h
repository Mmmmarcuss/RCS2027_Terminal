/**
 * 文件用途：规定需要计算时间间隔的模块，可以向哪里询问当前计时时刻。
 * 举个例子：模块调用now()，便可比较某字段距上次更新已经过去多久。
 * 谁来使用：正式实现读取本机时钟；测试实现可以人为推进时间，方便测试超时。
 * 开发时注意：本接口只有读取时间的方法，没有网络、回调或排队行为；返回值不是用于显示的年月日时分秒。
 */
#pragma once
#include "../FieldValidityTypes.h"

namespace terminal {
class IMonotonicClock {
public:
    virtual ~IMonotonicClock() = default;
    virtual MonotonicTimePoint now() const noexcept = 0;
};
}
