// 用途：从公共状态读取场上目标、建筑、标记和路径，供大小地图同时使用。
// 开发说明：只组织可显示的数据，不在界面层再次解析通信报文。
#pragma once
#include "terminal/StateTypes.h"
#include <QObject>
#include <QVariant>

namespace terminal::view_models {
class MapViewModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList robots READ robots NOTIFY robotsChanged)
    Q_PROPERTY(QVariantList structures READ structures NOTIFY structuresChanged)
    Q_PROPERTY(QVariantList paths READ paths NOTIFY pathsChanged)
    Q_PROPERTY(QVariantList marks READ marks NOTIFY marksChanged)
    Q_PROPERTY(QStringList mechanisms READ mechanisms NOTIFY mechanismsChanged)
    Q_PROPERTY(QVariantMap health READ health NOTIFY healthChanged)
    Q_PROPERTY(bool flipped READ flipped WRITE setFlipped NOTIFY flippedChanged)
    Q_PROPERTY(bool canMark READ canMark CONSTANT)
    Q_PROPERTY(bool selfOnly READ selfOnly CONSTANT)
public:
    void configure(RobotId robot, MapRole role, MapCalibration calibration);
    void updateFromSnapshot(const StateSnapshot& snapshot);
    void updateGlobalStatus(const QVariantMap& global, const QVariantList& healthRows,
                            const QVariantMap& mechanismFields = {});
    const QVariantList& robots() const { return robots_; }
    const QVariantList& structures() const { return structures_; }
    const QVariantList& paths() const { return paths_; }
    const QVariantList& marks() const { return marks_; }
    const QVariantMap& health() const { return health_; }
    const QStringList& mechanisms() const { return mechanisms_; }
    bool flipped() const { return flipped_; }
    bool canMark() const { return role_ != MapRole::Observer && arena::isRobot(boundId_); }
    bool selfOnly() const { return role_ == MapRole::SemiAutomatic; }
    void setFlipped(bool value);
signals:
    void robotsChanged();
    void structuresChanged();
    void mechanismsChanged();
    void pathsChanged();
    void marksChanged();
    void healthChanged();
    void flippedChanged();
    void resetSelection();
private:
    uint boundId_ = 0;
    bool flipped_ = false;
    MapRole role_ = MapRole::Observer;
    MapCalibration calibration_;
    QVariantList robots_, structures_, paths_, marks_;
    QVariantMap health_;
    QStringList mechanisms_;
};
}
