// 比赛栏按字段显示时效。结算结果只在结算阶段可见。
#include "terminal/view_models/MatchViewModel.h"
#include <QStringList>
namespace terminal::view_models {
namespace {
template<class T>
QString display(const FieldState<T>& field, QString text={}) {
    if (!field.value) return QStringLiteral("--");
    if (text.isEmpty()) text=QString::number(qint64(*field.value));
    switch (field.sourceAndValidity.freshness) {
    case DataFreshness::Fresh: return text;
    case DataFreshness::Degraded: return text+QStringLiteral("·延迟");
    case DataFreshness::Stale: return text+QStringLiteral("·过期");
    case DataFreshness::Expired: return QStringLiteral("失效");
    default: return QStringLiteral("--");
    }
}
QString clockText(const FieldState<std::int32_t>& seconds) {
    const auto n=seconds.value.value_or(0);
    if (n<0) return display(seconds);
    return display(seconds,QStringLiteral("%1:%2").arg(n/60,2,10,QChar('0')).arg(n%60,2,10,QChar('0')));
}
}
void MatchViewModel::updateFromSnapshot(const MatchSnapshot& m) {
    static const QStringList stages={"未开始","准备","十五秒自检","五秒倒计时","比赛中","比赛结算"};
    static const QStringList results={"平局","红胜","蓝胜"};
    static const QStringList reasons={"--","基地摧毁","控制度","全队总攻击伤害","全队剩余总血量","平局","异常终止","主裁手动判定"};
    const auto stage=m.stageCode.value.value_or(255);
    QStringList items{
        QStringLiteral("局次 %1/%2").arg(display(m.currentRound),display(m.totalRounds)),
        QStringLiteral("红 %1 : %2 蓝").arg(display(m.redScore),display(m.blueScore)),
        display(m.stageCode,stages.value(stage,QStringLiteral("未知阶段")))
    };
    if (stage==5) {
        items << display(m.gameResult,results.value(m.gameResult.value.value_or(255)))
              << display(m.endReason,reasons.value(m.endReason.value.value_or(255)));
    } else {
        items << QStringLiteral("剩余 %1").arg(clockText(m.remainingSeconds))
              << QStringLiteral("已过 %1").arg(clockText(m.elapsedSeconds));
        if (m.isPaused.value.value_or(false)) items << display(m.isPaused,QStringLiteral("暂停"));
    }
    const auto text=items.join(QStringLiteral("     "));
    if (summary_!=text) {
        summary_=text;
        emit summaryChanged();
    }
}
}
