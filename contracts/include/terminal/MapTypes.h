// 用途：约定 2027 RMUC 地图各数据源的米制坐标、机器人编号及显示时限。
// 开发说明：坐标标定只在协议边界使用。试验性雷达格式只用于模拟器，禁止当作正式定位。
#pragma once
#include "CommandTypes.h"
#include <cmath>

namespace terminal {
namespace arena {
inline constexpr double width = 28.0, height = 15.0;
inline constexpr std::array<int,4> numbers{1,3,4,7};
inline bool contains(double x, double y) {
    return x >= 0 && x <= width && y >= 0 && y <= height;
}
inline bool isRobot(std::uint32_t id) {
    if (id > 107) return false;
    const auto n = id % 100;
    return n == 1 || (n >= 3 && n <= 7);
}
inline bool validMark(const MapMarkIntent& mark, std::uint32_t bound = 0) {
    if (mark.sendScope > 2 || mark.mode < 1 || mark.mode > 4) return false;
    if (mark.mode == 4 && !((mark.ascii >= 'C' && mark.ascii <= 'L')
        || mark.ascii == 'N' || mark.ascii == 'O' || (mark.ascii >= 'Q' && mark.ascii <= 'Z'))) return false;
    if (mark.markType == 1) {
        if (mark.enemyId || !contains(mark.mapX, mark.mapY)) return false;
    } else if (mark.markType != 2 || !isRobot(mark.enemyId) || mark.mapX != 0 || mark.mapY != 0 ||
               (bound && (mark.enemyId >= 100) == (bound >= 100))) return false;
    if (!mark.sendScope && !mark.robotIds.front()) return false;
    bool padding = false;
    std::array<bool,108> seen{};
    for (const auto id : mark.robotIds) {
        if (!id) { padding = true; continue; }
        if (padding || !isRobot(id) || seen[id] || (bound && (id >= 100) != (bound >= 100))) return false;
        seen[id] = true;
    }
    return true;
}
}

enum class MapRole { Observer, Gunner, SemiAutomatic };
inline bool maySendMark(const MapMarkIntent& mark, MapRole role, std::uint32_t bound) {
    if (!arena::isRobot(bound) || !arena::validMark(mark,bound)) return false;
    return role==MapRole::Gunner || (role==MapRole::SemiAutomatic && !mark.sendScope &&
        mark.robotIds[0]==bound && !mark.robotIds[1]);
}
struct MapCalibration {
    double positionMetersPerUnit = 1;
    double markMetersPerUnit = 1;
    double pathMetersPerOffset = 0.1;
    bool pathOffsetsFromPrevious = false;
    bool yawClockwise = true;
    double northOffsetDegrees = 0;
};
struct MapPoint { double x = 0, y = 0; };
struct PlannedPath {
    RobotId sender;
    std::uint32_t intention = 0;
    std::array<MapPoint,50> points{};
};
struct RadarContact {
    RobotId robotId;
    MapPoint position;
    std::uint32_t highlight = 0;
};
using RadarScan = std::array<RadarContact,8>;
using MapContent = std::variant<PlannedPath, RadarScan, MapMarkIntent>;
struct MapUpdate {
    DataSourceInfo sourceInfo;
    MapContent content;
};
template<class T> struct TimedMapItem {
    T value;
    MonotonicTimePoint receivedAt;
};
struct MapSnapshot {
    std::vector<TimedMapItem<PlannedPath>> paths;
    std::optional<TimedMapItem<RadarScan>> radar;
    std::vector<TimedMapItem<MapMarkIntent>> marks;
};
}
