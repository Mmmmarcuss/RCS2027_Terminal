/**
 * 文件用途：统一位置、关节角度和坐标系的写法。
 * 举个例子：例如CartesianPosition中的xMeters使用米，关节的positionRadians使用弧度。
 * 谁来使用：地图、机械臂反馈和未来控制目标使用这些类型，避免接收方猜测单位。
 * 开发时注意：这里只保存坐标和角度；不计算机械臂运动，不负责地图坐标转换。
 */
#pragma once

#include <optional>
#include <string>
#include <vector>

namespace terminal {
struct CartesianPosition { double xMeters = 0; double yMeters = 0; std::optional<double> zMeters; };
struct JointMeasurement { std::string jointId; double positionRadians = 0; };
struct JointTarget { std::string jointId; double positionRadians = 0; };
struct CoordinateFrame { std::string frameId; std::string calibrationVersion; };
}
