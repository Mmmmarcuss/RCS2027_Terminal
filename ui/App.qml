// 用途：创建终端窗口。
// 开发说明：页面组合由 AppShell 负责。
import QtQuick
import "shell"

Window {
    visible: true
    width: Math.min(1240, Math.max(minimumWidth, Screen.desktopAvailableWidth - 32))
    height: Math.min(790, Math.max(minimumHeight, Screen.desktopAvailableHeight - 60))
    minimumWidth: 680
    minimumHeight: 550
    color: "#101822"
    title: "RCS 2027 · 状态终端"
    AppShell { anchors.fill: parent }
}
