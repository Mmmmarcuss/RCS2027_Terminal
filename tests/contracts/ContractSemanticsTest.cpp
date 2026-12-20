/**
 * 文件功用：验证公共契约关键语义与安全默认状态。
 * 开发说明：这些是值类型与边界测试，不代表网络、机器人、视频或UI业务已实现。
 */
#include "terminal/StateTypes.h"
#include "terminal/CommandTypes.h"
#include "terminal/VideoTypes.h"
#include "terminal/TerminalSyncTypes.h"
#include "terminal/interfaces/IMonotonicClock.h"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <type_traits>

void require(bool ok, const char* failureMessage) { if (!ok) throw std::runtime_error(failureMessage); }
int main() {
    using namespace terminal;
    try {
        RobotDynamicUpdate robotUpdate;
        require(!robotUpdate.currentHealth.has_value() && !robotUpdate.canRemoteAmmo.has_value(), "missing fields must be absent");
        robotUpdate.currentHealth = 0;
        robotUpdate.canRemoteAmmo = false;
        require(robotUpdate.currentHealth.has_value() && robotUpdate.currentHealth.value() == 0, "explicit zero must be present");
        require(robotUpdate.canRemoteAmmo.has_value() && !robotUpdate.canRemoteAmmo.value(), "explicit false must be present");
        robotUpdate.currentHealth = std::numeric_limits<std::uint32_t>::max();
        require(robotUpdate.currentHealth.value() == 4294967295u, "uint32 range must be preserved");
        RobotDynamicSnapshot robotSnapshot;
        require(!robotSnapshot.currentHealth.value && robotSnapshot.currentHealth.sourceAndValidity.freshness == DataFreshness::Unknown, "robotSnapshot must initially be unknown");
        require(!robotSnapshot.currentHealth.sourceAndValidity.lastValidReceivedAt, "unknown fields must not have valid timestamps");
        CommandIntent commandIntent;
        require(std::holds_alternative<std::monostate>(commandIntent.payload), "default command must be non-executable");
        CommandOutcome commandOutcome;
        require(commandOutcome.state == CommandState::Created && commandOutcome.evidence == CommandOutcomeEvidence::LocalDecision, "default outcome must not imply execution");
        auto failedOperation = OperationStatus::failure({OperationErrorCode::Unsupported, "placeholder", false});
        require(!failedOperation.ok() && failedOperation.error().code == OperationErrorCode::Unsupported, "explicit failure must remain failure");
        require(successfulOperation().ok(), "explicit success status failed");
        static_assert(!std::is_default_constructible_v<OperationStatus>);
        VideoPlane videoPlane;
        require(!videoPlane.hasValidRange(), "missing video storage must be invalid");
        videoPlane.pixelStorage = std::make_shared<const std::vector<std::uint8_t>>(8, 0);
        videoPlane.byteOffset = 4; videoPlane.byteCount = 4;
        require(videoPlane.hasValidRange(), "valid plane range failed");
        videoPlane.byteOffset = 9;
        require(!videoPlane.hasValidRange(), "out-of-range plane offset accepted");
        videoPlane.byteOffset = 1; videoPlane.byteCount = std::numeric_limits<std::size_t>::max();
        require(!videoPlane.hasValidRange(), "overflowing plane range accepted");
        TerminalSyncMessage syncMessage;
        require(std::holds_alternative<std::monostate>(syncMessage.payload), "default peer payload must be empty");
        std::cout << "PASS: contract presence, defaults, uint32, explicit results, video ownership bounds and peer defaults\n";
        return 0;
    } catch (const std::exception& testError) {
        std::cerr << "FAIL: " << testError.what() << '\n';
        return 1;
    }
}
