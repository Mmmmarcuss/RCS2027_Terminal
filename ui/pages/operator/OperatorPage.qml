// 用途：放置操作手使用的状态卡片。
// 开发说明：本地播放时显示视频，其他模式保留状态卡片。
import QtQuick
import "../../components"

Item {
    RobotStatusCard { anchors.fill: parent; visible: !videoEnabled }
    VideoView { anchors.fill: parent; visible: videoEnabled }
}
