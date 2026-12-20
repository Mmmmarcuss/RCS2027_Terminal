/**
 * 文件用途：规定操作请求交给命令服务时，可以调用哪些函数。
 * 举个例子：submit提交一次操作；cancel尝试取消本地请求；subscribe登记这次处理过程的观察函数。
 * 谁来使用：页面或输入模块提交请求，具体命令服务负责检查、排队和通知结果。
 * 开发时注意：本接口不会直接驱动机器人；取消本地请求不保证能撤销已发送或已执行的动作。
 */
#pragma once
#include "../CommandTypes.h"
#include <functional>

namespace terminal {
using CommandObserver = std::function<void(const CommandOutcome&)>;
class ICommandService {
public:
    virtual ~ICommandService() = default;
    virtual OperationResult<RequestId> submit(const CommandIntent& intent) = 0;
    virtual OperationStatus cancel(const RequestId& requestId) = 0;
    virtual SubscriptionId subscribe(CommandObserver observer) = 0;
    virtual void unsubscribe(SubscriptionId subscriptionId) = 0;
};
}
