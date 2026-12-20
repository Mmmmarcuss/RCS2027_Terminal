// 用途：单独显示 MQTT 连接状态。
// 开发说明：对外接口见下方声明，实现放在对应的 cpp 文件。
#pragma once
#include "terminal/MqttTransportTypes.h"
#include <QObject>
#include <QString>

namespace terminal::view_models {
class LinkStatusViewModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString connectionText READ connectionText NOTIFY connectionTextChanged)
public:
    QString connectionText() const { return connectionText_; }
    void updateLinkStatus(const MqttLinkStatus& linkStatus);
signals:
    void connectionTextChanged();
private:
    QString connectionText_ = QStringLiteral("未连接");
};
}
