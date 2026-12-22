// 用途：创建终端窗口。
// 开发说明：页面组合由 AppShell 负责。
import QtQuick
import "shell"

Window {
    visible: !gpuVideo
    width: 1024
    height: 680
    minimumWidth: 680
    minimumHeight: 550
    color: "#101822"
    title: "RCS 2027 · 状态终端"
    AppShell { anchors.fill: parent }
}
