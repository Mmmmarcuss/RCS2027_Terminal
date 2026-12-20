/**
 * 文件用途：规定界面等模块怎样读取当前状态，或登记一个状态更新通知函数。
 * 举个例子：snapshot读取当前状态副本；subscribe登记更新通知；unsubscribe取消该通知。
 * 谁来使用：展示模型和其他只读使用方通过这个入口获得同一个状态来源。
 * 开发时注意：这个入口不能修改血量等状态；返回的副本不会随以后收到的数据自动改变。
 */
#pragma once
#include "../StateTypes.h"
#include <functional>

namespace terminal {
using StateObserver = std::function<void(const StateSnapshot&)>;
class IStateReader {
public:
    virtual ~IStateReader() = default;
    virtual StateSnapshot snapshot() const = 0;
    virtual SubscriptionId subscribe(StateObserver observer) = 0;
    virtual void unsubscribe(SubscriptionId subscriptionId) = 0;
};
}
