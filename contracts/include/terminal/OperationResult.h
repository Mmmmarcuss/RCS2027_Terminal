/**
 * 文件用途：规定一个函数怎样告诉调用者：本地处理成功了，或者失败了及其原因。
 * 举个例子：例如命令还没排入发送队列，就返回NotConnected并说明当前没有连接。
 * 谁来使用：OperationResult可以在成功时带回数据；OperationStatus只表示成功或失败，不附带成功数据。
 * 开发时注意：使用者先检查ok()再取value()或error()；本地成功不能当作机器人执行成功。
 */
#pragma once

#include <string>
#include <utility>
#include <variant>

namespace terminal {
enum class OperationErrorCode {
    NotImplemented, Unsupported, InvalidArgument, InvalidPayload, NotConnected,
    WrongSession, StaleData, PermissionDenied, RateLimited, QueueFull,
    Cancelled, Timeout, ProtocolMismatch, IoError, InternalError
};
struct Error {
    OperationErrorCode code = OperationErrorCode::NotImplemented;
    std::string message;
    bool isRetryable = false;
};
template<class T> class OperationResult {
public:
    static OperationResult success(T value) { return OperationResult(std::move(value)); }
    static OperationResult failure(Error error) { return OperationResult(std::move(error)); }
    bool ok() const noexcept { return std::holds_alternative<T>(valueOrError_); }
    const T& value() const { return std::get<T>(valueOrError_); }
    const Error& error() const { return std::get<Error>(valueOrError_); }
private:
    explicit OperationResult(T value) : valueOrError_(std::move(value)) {}
    explicit OperationResult(Error error) : valueOrError_(std::move(error)) {}
    std::variant<T, Error> valueOrError_;
};
struct NoResultData {};
using OperationStatus = OperationResult<NoResultData>;
inline OperationStatus successfulOperation() { return OperationStatus::success(NoResultData{}); }
}
