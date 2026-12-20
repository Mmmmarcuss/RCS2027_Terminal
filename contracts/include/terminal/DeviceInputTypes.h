/**
 * 文件用途：规定电脑从未来控制器设备收到的一次输入包含什么。
 * 举个例子：例如设备编号、各轴的值和单位、按钮、输入序号，以及是否请求使能。
 * 谁来使用：设备适配器产生DeviceInputSample，再交给输入处理与控制权管理模块。
 * 开发时注意：这是操作手手中设备的输入，不是实车反馈；按下使能按钮也不代表机器人已经使能。
 */
#pragma once

#include "FieldValidityTypes.h"
#include <string>
#include <vector>

namespace terminal {
enum class InputAxisUnit { Raw, Normalized, Radians, Meters };
enum class InputValidity { Unknown, Valid, Invalid };
struct InputAxisSample { std::string axisId; double value = 0; InputAxisUnit unit = InputAxisUnit::Raw; };
struct InputDeviceInfo {
    DeviceId deviceId;
    std::string deviceProfile;
    std::vector<std::string> axisIds;
    bool isConnected = false;
};
struct DeviceInputSample {
    DeviceId deviceId;
    SessionGeneration sessionGeneration = 0;
    SequenceNumber sequenceNumber = 0;
    MonotonicTimePoint receivedAt{};
    InputValidity validity = InputValidity::Unknown;
    std::vector<InputAxisSample> axes;
    std::uint64_t buttonMask = 0;
    bool isEnableRequested = false;
};
}
