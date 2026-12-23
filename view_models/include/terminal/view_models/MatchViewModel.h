// 将比赛快照转换成比赛栏文字。以服务器时间为准，暂停和断线期间不自行走秒。
#pragma once
#include "terminal/StateTypes.h"
#include <QObject>
#include <QString>
namespace terminal::view_models {
class MatchViewModel final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString summary READ summary NOTIFY summaryChanged)
public:
    QString summary() const { return summary_; }
    void updateFromSnapshot(const MatchSnapshot& match);
signals:
    void summaryChanged();
private:
    QString summary_=QStringLiteral("等待比赛数据");
};
}
