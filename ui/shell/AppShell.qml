// 用途：显示当前运行模式、连接和操作手页面。
// 开发说明：连接状态与血量有效性分别绑定。
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import "../pages/operator"

Item {
    anchors.margins: 32
    Connections {
        target: Qt.application
        function onStateChanged() {
            if (Qt.application.state !== Qt.ApplicationActive) messagePanel.stopStream()
        }
    }
    Text {
        id: modeLabel
        color: "#a7c6df"
        text: videoEnabled ? "本地视频  /  操作手" : competitionMode ? "正式连接配置  /  操作手" : simulationEnabled ? "本机模拟  /  操作手" : "离线预览  /  操作手"
        font.pixelSize: 17
    }
    Text {
        anchors.right: parent.right
        objectName: "connectionLabel"
        text: "MQTT  ·  " + linkStatusViewModel.connectionText
        color: "#deebf5"
        font.pixelSize: 16
    }
    Button {
        id: toggle
        anchors.horizontalCenter: parent.horizontalCenter
        checkable: true
        onCheckedChanged: messagePanel.stopStream()
        text: checked ? (videoEnabled ? "返回视频" : "返回机器人状态") : "裁判系统消息"
    }
    OperatorPage {
        visible: !toggle.checked
        anchors { top: modeLabel.bottom; topMargin: 24; bottom: parent.bottom; left: parent.left; right: parent.right }
    }
    RowLayout {
        visible: toggle.checked
        anchors { top: toggle.bottom; topMargin: 16; bottom: parent.bottom; left: parent.left; right: parent.right }
        spacing: 20
        ColumnLayout {
            Layout.fillHeight: true
            Layout.preferredWidth: 450
            Label { text: "下行 · 最近一包（bytes 为 Base64）"; color: "white" }
            ComboBox {
                id: incoming
                Layout.fillWidth: true
                model: messagePanel.incoming
                onActivated: output.text = messagePanel.latest(currentText)
            }
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                TextArea {
                    id: output
                    readOnly: true
                    color: "white"
                    wrapMode: TextEdit.WrapAnywhere
                    text: "尚未收到"
                    textFormat: TextEdit.PlainText
                }
            }
            Connections {
                target: messagePanel
                function onReceived(name) {
                    if (name === incoming.currentText) output.text = messagePanel.latest(name)
                }
                function onLinkChanged() {
                    output.text = messagePanel.latest(incoming.currentText)
                    confirm.checked = false
                }
            }
        }
        ColumnLayout {
            Layout.preferredWidth: 450
            Layout.fillHeight: true
            Label { text: "上行 · 指令参数（bytes 为十进制数组）"; color: "white" }
            ComboBox {
                id: outgoing
                Layout.fillWidth: true
                model: messagePanel.outgoing
                onActivated: input.text = messagePanel.sample(currentText)
            }
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                TextArea {
                    id: input
                    color: "white"
                    text: messagePanel.sample(outgoing.currentText)
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.WrapAnywhere
                    onTextChanged: confirm.checked = false
                }
            }
            CheckBox {
                id: confirm
                visible: competitionMode
                contentItem: Text {
                    leftPadding: 32
                    color: "orange"
                    text: "确认向现场发送一次，已核对控制来源"
                }
            }
            Button {
                visible: outgoing.currentText === "KeyboardMouseControl" || outgoing.currentText === "CustomControl"
                enabled: messagePanel.connected && (!competitionMode || confirm.checked)
                text: "按住周期发送当前值（上限 75 Hz）"
                onPressed: messagePanel.startStream(outgoing.currentText, input.text)
                onReleased: { messagePanel.stopStream(); confirm.checked = false }
                onCanceled: { messagePanel.stopStream(); confirm.checked = false }
            }
            Button {
                visible: outgoing.currentText !== "KeyboardMouseControl" && outgoing.currentText !== "CustomControl"
                text: competitionMode ? "发送到现场" : "发送到模拟器"
                enabled: messagePanel.connected && (!competitionMode || confirm.checked)
                onClicked: {
                    messagePanel.send(outgoing.currentText, input.text)
                    confirm.checked = false
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                color: "white"
                text: messagePanel.delivery
            }
        }
    }
}
