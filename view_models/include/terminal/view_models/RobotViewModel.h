// 用途：将绑定机器人的动态数据及各自的有效性转换成 QML 属性。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/StateTypes.h"
#include <QObject>
#include <QString>
#include <QVariantMap>

namespace terminal::view_models {
class RobotViewModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString healthText READ healthText NOTIFY healthTextChanged)
    Q_PROPERTY(QString healthDataStatusText READ healthDataStatusText NOTIFY healthDataStatusTextChanged)
    Q_PROPERTY(QVariantMap dynamicFields READ dynamicFields NOTIFY dynamicFieldsChanged)
public:
    RobotViewModel();
    QVariantMap dynamicFields() const { return dynamicFields_; }
    QString healthText() const { return healthText_; }
    QString healthDataStatusText() const { return healthDataStatusText_; }
    void updateFromSnapshot(const RobotDynamicSnapshot& robotSnapshot);
signals:
    void dynamicFieldsChanged();
    void healthTextChanged();
    void healthDataStatusTextChanged();
private:
    QVariantMap dynamicFields_;
    QString healthText_ = QStringLiteral("--");
    QString healthDataStatusText_ = QStringLiteral("未收到");
};
}
