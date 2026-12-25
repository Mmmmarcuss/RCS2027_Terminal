// 用途：保留机器人状态和视频页面，提供与战术地图共享数据的小地图。
// 开发说明：空间不足时通过顶部按钮打开大图，避免遮挡状态数字。
import QtQuick
import "../../components"

Item {
    id: page
    signal openMap()
    readonly property bool showMini: videoEnabled || (height >= (width < 900 ? 595 : 535))
    RobotStatusCard {
        anchors { top: parent.top; left: parent.left; right: parent.right; bottom: parent.bottom }
        anchors.bottomMargin: page.showMini ? mini.height + 14 : 0
        visible: !videoEnabled
    }
    VideoView { anchors.fill: parent; visible: videoEnabled }
    Rectangle {
        id: mini
        visible: page.showMini
        anchors { bottom: parent.bottom; right: parent.right; margins: videoEnabled ? 12 : 0 }
        width: Math.min(videoEnabled ? parent.width * 0.25 : parent.width * 0.46, parent.height * 0.47, 378)
        height: width * 15/28 + 8
        radius: 5
        color: "#0a1722"
        border.color: "#425a6d"
        MapView {
            id: overview
            objectName: "miniMap"
            anchors.fill: parent
            anchors.margins: 4
            compact: true
            onExpand: page.openMap()
        }
    }
    Column {
        visible: page.showMini && !videoEnabled
        anchors { verticalCenter: mini.verticalCenter; left: parent.left }
        spacing: 9
        Text { color: "#eef6fc"; text: "战场概览"; font { pixelSize: 18; bold: true } }
        Text {
            color: "#abc4d7"; font.pixelSize: 14
            text: (mapViewModel.flipped ? "蓝方在左" : "红方在左") + "   ·   " +
                  (mapViewModel.robots.length ? mapViewModel.robots.length + " 台定位" : "暂无定位") +
                  "   ·   " + mapViewModel.marks.length + " 个标记"
        }
        Text { color: "#74ddcc"; text: "点击小地图或按 M 展开"; font.pixelSize: 13 }
    }
}
