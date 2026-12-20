/**
 * 文件用途：规定业务模块怎样提交记录，以及怎样查看记录模块是否工作正常。
 * 举个例子：tryRecord尝试把记录放入后台队列；requestFlush提出写出积压内容的请求；status读取状态。
 * 谁来使用：文件或SQLite记录器以后实现这些函数，其他模块无需直接访问磁盘。
 * 开发时注意：调用不能卡住实时处理；入队成功不表示已经落盘，flush请求返回也不能直接当作所有数据已保存。
 */
#pragma once
#include "../RecordingTypes.h"
#include <functional>

namespace terminal {
class IRecorder {
public:
    virtual ~IRecorder() = default;
    virtual OperationStatus tryRecord(const RecordEntry& entry) = 0;
    virtual OperationStatus requestFlush() = 0;
    virtual RecorderStatus status() const = 0;
    virtual void setStatusObserver(std::function<void(const RecorderStatus&)> observer) = 0;
};
}
