// 用途：显示当前运行模式、连接和操作手页面。
// 开发说明：连接状态与血量有效性分别绑定。
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import "../pages/operator"
import "../components"

Item {
    id: shell
    anchors.margins: 18
    function showMap() {
        toggle.checked = false
        mapToggle.checked = true
    }
    Shortcut {
        sequence: "M"
        enabled: !toggle.checked && !battlefield.opened
        onActivated: mapToggle.checked = !mapToggle.checked
    }
    Connections {
        target: Qt.application
        function onStateChanged() {
            if (Qt.application.state !== Qt.ApplicationActive) messagePanel.stopStream()
        }
    }
    Text {
        id: modeLabel
        anchors.verticalCenter: toggle.verticalCenter
        width: toggle.x - 8
        elide: Text.ElideRight
        color: "#a7c6df"
        text: typeof udpVideo !== "undefined" && udpVideo ? "UDP 图传  /  操作手" : videoEnabled ? "本地视频  /  操作手" : competitionMode ? "正式连接配置  /  操作手" : simulationEnabled ? "本机模拟  /  操作手" : "离线预览  /  操作手"
        font.pixelSize: shell.width < 760 ? 14 : 17
    }
    Text {
        anchors.right: parent.right
        anchors.verticalCenter: toggle.verticalCenter
        objectName: "connectionLabel"
        text: "MQTT  ·  " + linkStatusViewModel.connectionText
        color: "#deebf5"
        width: parent.width - mapToggle.x - mapToggle.width - 8
        horizontalAlignment: Text.AlignRight
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: 10
        font.pixelSize: 16
    }
    component ModeButton: Button {
        id: button
        implicitWidth: Math.max(78,contentItem.implicitWidth + 26)
        implicitHeight: 34
        background: Rectangle {
            radius: 5
            color: button.checked ? "#19524f" : button.hovered ? "#2d475c" : "#203142"
            border.color: button.checked ? "#59bfae" : button.visualFocus ? "#e5faff" : "#2d4354"
        }
        contentItem: Text {
            text: button.text
            font { pixelSize: 14; weight: Font.DemiBold }
            color: button.checked ? "#9bf4df" : "#c4d7e6"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }
    ModeButton {
        id: toggle
        x: (parent.width - width - fieldButton.width - mapToggle.width - 12) / 2
        checkable: true
        onCheckedChanged: {
            messagePanel.stopStream()
            if (checked) mapToggle.checked = false
        }
        text: checked ? (videoEnabled ? "返回视频" : "返回机器人状态") : "裁判系统消息"
    }
    Text {
        id: matchBar
        objectName: "matchBar"
        visible: !toggle.checked
        anchors { top: toggle.bottom; topMargin: 6; left: parent.left; right: parent.right }
        horizontalAlignment: Text.AlignHCenter
        font.pixelSize: 16
        minimumPixelSize: 11
        fontSizeMode: Text.HorizontalFit
        color: "#deebf5"
        text: matchViewModel.summary
    }
    ModeButton {
        id: fieldButton
        anchors.left: toggle.right
        anchors.leftMargin: 6
        text: "战场"
        onClicked: battlefield.open()
    }
    ModeButton {
        id: mapToggle
        objectName: "mapToggle"
        anchors.left: fieldButton.right
        anchors.leftMargin: 6
        checkable: true
        text: checked ? "返回操作页" : "地图  M"
        onCheckedChanged: {
            if (checked) {
                messagePanel.stopStream()
                toggle.checked = false
            }
        }
    }
    Popup {
        id: battlefield
        anchors.centerIn: parent
        width: Math.min(720,parent.width)
        height: parent.height - 20
        modal: true
        background: Rectangle { color: "#182637" }
        ColumnLayout {
            anchors.fill: parent
            Label { color: "white"; text: "双方血量 · 绿色为本机 · 预计读条按正常速度、未兑换计算" }
            Repeater {
                model: messagePanel.teamHealth
                RowLayout {
                    required property var modelData
                    Label {
                        Layout.preferredWidth: 135
                        color: "white"
                        text: (modelData.ally ? "己方 " : "敌方 ") + modelData.number + " 号    " + (modelData.hp < 0 ? "--" : modelData.hp)
                    }
                    Rectangle {
                        implicitHeight: 10
                        implicitWidth: Math.max(0,modelData.hp)*0.30
                        color: modelData.self ? "#4cdf96" : modelData.blue ? "#52aaff" : "#ff6868"
                    }
                    Label { color: "#ffce76"; text: modelData.estimate>0 ? "预计读条约 " + modelData.estimate + " 秒" : "" }
                }
            }
            Label {
                property var r: messagePanel.status.RobotRespawnStatus || ({})
                color: "white"
                text: r.isPendingRespawn ? "本机复活进度 "+(r.currentRespawnProgress ?? "--")+" / "+(r.totalRespawnProgress ?? "--")+"  金币 "+(r.goldCostForRespawn ?? "--") : "本机无有效待复活信息"
            }
            RowLayout {
                Button {
                    text: "确认免费复活"
                    enabled: !!messagePanel.status.RobotRespawnStatus?.isPendingRespawn && !!messagePanel.status.RobotRespawnStatus?.canFreeRespawn
                    onClicked: messagePanel.send("CommonCommand", JSON.stringify({cmd_type:3,param:0}))
                }
                Button {
                    text: "花费金币立即复活"
                    enabled: !!messagePanel.status.RobotRespawnStatus?.isPendingRespawn && !!messagePanel.status.RobotRespawnStatus?.canPayForRespawn
                    onClicked: messagePanel.send("CommonCommand", JSON.stringify({cmd_type:4,param:0}))
                }
                Button { text: "关闭"; onClicked: battlefield.close() }
            }
            Label { color: "#ccddee"; text: messagePanel.delivery }
            ComboBox { id: category; model: ["有效状态","本局事件","本机规则参考"] }
            ScrollView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                TextArea {
                    readOnly: true
                    color: "#ccddee"
                    property var robot: messagePanel.status.RobotStaticStatus || ({})
                    text: !battlefield.visible ? "" : JSON.stringify(category.currentIndex===0 ? messagePanel.status :
                        category.currentIndex===1 ? messagePanel.history :
                        messagePanel.attributes(boundRobotId%100,robot.level||0,robot.performanceSystemChassis||0,robot.performanceSystemShooter||0,-1),null,2)
                }
            }
        }
    }
    MapPanel {
        objectName: "mapPanel"
        visible: mapToggle.checked
        anchors { top: matchBar.bottom; topMargin: 10; bottom: parent.bottom; left: parent.left; right: parent.right }
    }
    OperatorPage {
        visible: !toggle.checked && !mapToggle.checked
        onOpenMap: shell.showMap()
        anchors { top: matchBar.bottom; topMargin: 10; bottom: parent.bottom; left: parent.left; right: parent.right }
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
