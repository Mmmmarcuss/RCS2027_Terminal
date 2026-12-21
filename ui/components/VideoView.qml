// 用途：显示画面和播放进度。
// 开发说明：状态文字独立覆盖在画面上，不修改原始像素。
import QtQuick
import Terminal.Video 1.0

Rectangle {
    color: "black"
    VideoItem { anchors.fill: parent; presenter: videoPresenter }
    Rectangle {
        anchors { left: parent.left; top: parent.top; margins: 8 }
        color: "#99000000"
        width: Math.min(parent.width - 16, Math.max(statusLabel.implicitWidth, statistics.implicitWidth) + 16)
        height: statusLabel.height + statistics.height + 16
        Text {
            id: statusLabel
            objectName: "videoStatusLabel"
            x: 8; y: 6
            text: videoPresenter.statusText
            textFormat: Text.PlainText
            color: "white"
        }
        Text {
            id: statistics
            objectName: "videoStatistics"
            x: 8; y: statusLabel.height + 10
            text: videoPresenter.statisticsText
            textFormat: Text.PlainText
            color: "white"
        }
    }
}
