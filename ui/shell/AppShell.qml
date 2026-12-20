// 用途：显示当前运行模式、连接和操作手页面。
// 开发说明：连接状态与血量有效性分别绑定。
import QtQuick
import "../pages/operator"

Item {
    anchors.margins: 32
    Text {
        id: modeLabel
        color: "#a7c6df"
        text: simulationEnabled ? "本机模拟  /  操作手" : "离线预览  /  操作手"
        font.pixelSize: 17
    }
    Text {
        anchors.right: parent.right
        objectName: "connectionLabel"
        text: "MQTT  ·  " + linkStatusViewModel.connectionText
        color: "#deebf5"
        font.pixelSize: 16
    }
    OperatorPage {
        anchors { top: modeLabel.bottom; topMargin: 24; bottom: parent.bottom; left: parent.left; right: parent.right }
    }
}
