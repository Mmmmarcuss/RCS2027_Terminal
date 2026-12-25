// 用途：操作手查看战场、调整视角、选择目标和接收方，确认后发送标记。
// 开发说明：草稿使用场地坐标，所有上行继续走 MessagePanel 和统一的角色校验、限频。
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: panel
    property string feedback: ""
    property point selection: Qt.point(-1, -1)
    property var recipients: [boundRobotId]
    readonly property bool blue: boundRobotId >= 100
    readonly property bool byId: targetMode.currentIndex === 1
    readonly property var robotNumbers: [1, 3, 4, 5, 6, 7]
    readonly property bool narrow: width < 920
    readonly property bool ready: (byId || selection.x >= 0) && (scope.currentIndex !== 0 || recipients.length > 0)
    readonly property var latest: mapViewModel.marks.length ? mapViewModel.marks[mapViewModel.marks.length - 1] : null
    function clearDraft() {
        selection = Qt.point(-1, -1)
        confirm.checked = false
        targetMode.currentIndex = 0
    }
    function resetSession() {
        clearDraft()
        scope.currentIndex = 0
        action.currentIndex = 0
        recipients = [boundRobotId]
        feedback = ""
    }
    function sendDraft() {
        if (!ready || !mapViewModel.canMark || !messagePanel.connected || (competitionMode && !confirm.checked)) return
        const ids = scope.currentIndex === 0 ? recipients.slice() : []
        while (ids.length < 7) ids.push(0)
        feedback = ""
        const sent = messagePanel.send("MapClickCmd", JSON.stringify({
            is_send_all: scope.currentIndex, robot_id: ids, mode: action.currentIndex + 1,
            enemy_id: byId ? (blue ? 0 : 100) + robotNumbers[enemy.currentIndex] : 0,
            ascii: action.currentIndex === 3 ? letter.currentText.charCodeAt(0) : 0,
            type: byId ? 2 : 1, map_x: byId ? 0 : selection.x, map_y: byId ? 0 : selection.y
        }))
        feedback = messagePanel.delivery
        confirm.checked = false
        if (sent) clearDraft()
    }
    onVisibleChanged: if (!visible) clearDraft()
    Connections {
        target: messagePanel
        function onLinkChanged() { panel.resetSession() }
        function onDeliveryChanged() {
            if (messagePanel.delivery.startsWith("MapClickCmd")) panel.feedback = messagePanel.delivery
        }
    }
    Connections {
        target: mapViewModel
        function onResetSelection() { panel.resetSession() }
    }
    component Caption: Text {
        color: "#a6bbcb"
        font.pixelSize: 13
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
    component ActionButton: Button {
        id: control
        property bool accent: false
        implicitHeight: 32
        implicitWidth: Math.max(32, contentItem.implicitWidth + 22)
        opacity: enabled ? 1 : 0.46
        contentItem: Text {
            text: control.text
            color: control.accent || control.checked ? "#091e24" : "#dcebf3"
            font { pixelSize: 13; weight: Font.DemiBold }
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 5
            color: control.down ? "#379b98" : control.accent || control.checked
                ? (control.hovered ? "#8aefe1" : "#68dccc") : (control.hovered ? "#315067" : "#233749")
            border.color: control.visualFocus ? "#e5faff" : "transparent"
        }
    }
    component Choice: ComboBox {
        id: choice
        implicitHeight: 32
        width: parent.width
        font.pixelSize: 13
        background: Rectangle {
            color: "#223547"
            radius: 4
            border.color: choice.activeFocus ? "#60dfc7" : "#304556"
        }
        contentItem: Text {
            leftPadding: 10
            text: choice.displayText
            verticalAlignment: Text.AlignVCenter
            color: "#e5f3ff"
            font.pixelSize: 13
        }
        indicator: Text {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: "▼"; font.pixelSize: 10; color: "#b5ccdd"
        }
        onCurrentIndexChanged: if (confirm) confirm.checked = false
    }
    RowLayout {
        anchors.fill: parent
        spacing: 12
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 9
            RowLayout {
                spacing: 6
                Layout.fillWidth: true
                Caption {
                    text: panel.narrow ? "战术地图" : "战术地图   /   RMUC 2027"
                    color: "#ebf6ff"
                    font { pixelSize: 17; weight: Font.DemiBold }
                    Layout.fillWidth: true
                }
                ActionButton {
                    objectName: "flipMap"
                    text: mapViewModel.flipped ? "切换 · 蓝方在左" : "切换 · 红方在左"
                    onClicked: mapViewModel.flipped = !mapViewModel.flipped
                }
                ActionButton { text: "−"; onClicked: fieldMap.zoomAt(0.8, fieldMap.width/2, fieldMap.height/2) }
                ActionButton {
                    objectName: "resetMap"
                    text: Math.round(fieldMap.zoom * 100) + "%"
                    onClicked: fieldMap.resetView()
                }
                ActionButton {
                    objectName: "zoomMap"
                    text: "+"
                    onClicked: fieldMap.zoomAt(1.25, fieldMap.width/2, fieldMap.height/2)
                }
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.minimumHeight: 120
                color: "#09131d"
                radius: 5
                MapView {
                    id: fieldMap
                    objectName: "largeMap"
                    anchors.fill: parent
                    draft: panel.byId ? Qt.point(-1, -1) : panel.selection
                    onPicked: position => {
                        targetMode.currentIndex = 0
                        panel.selection = position
                        confirm.checked = false
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: panel.narrow ? 8 : 16
                Caption { text: "● 本机"; color: "#52efac" }
                Caption { text: "━ 路径"; color: "#64eadc" }
                Caption { text: "◇ 收到标记"; color: "#ffd176" }
                Caption {
                    Layout.fillWidth: true
                    text: mapViewModel.robots.length ? mapViewModel.robots.length + " 台定位" : "暂无定位"
                }
                Caption {
                    text: fieldMap.cursorPosition.x >= 0 ? "X " + fieldMap.cursorPosition.x.toFixed(2) +
                        "   Y " + fieldMap.cursorPosition.y.toFixed(2) + " m" :
                        (panel.narrow ? "28 × 15 m" : "滚轮缩放 · 右键拖动 · 点击百分比复位")
                }
            }
            GridLayout {
                columns: panel.narrow ? 2 : 4
                columnSpacing: 6
                rowSpacing: 6
                Layout.fillWidth: true
                Repeater {
                    model: mapViewModel.structures
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        Layout.preferredHeight: 54
                        radius: 5
                        color: "#182634"
                        Caption {
                            anchors { left: parent.left; leftMargin: 10; top: parent.top; topMargin: 6; right: parent.right }
                            text: modelData.label + "   " + modelData.hp
                            color: modelData.blue ? "#83c7ff" : "#ff9796"
                            font.weight: Font.DemiBold
                        }
                        Caption {
                            anchors { left: parent.left; leftMargin: 10; bottom: parent.bottom; bottomMargin: 6; right: parent.right }
                            text: modelData.info
                            font.pixelSize: 12
                        }
                    }
                }
            }
        }
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: panel.narrow ? 206 : 246
            radius: 7
            color: "#182634"
            Flickable {
                id: controls
                anchors.fill: parent
                anchors.margins: 13
                contentWidth: width
                contentHeight: form.height
                flickableDirection: Flickable.VerticalFlick
                boundsBehavior: Flickable.StopAtBounds
                clip: true
                ScrollBar.vertical: ScrollBar {
                    policy: ScrollBar.AsNeeded
                    visible: size < 1
                    width: 5
                    contentItem: Rectangle { radius: 3; color: "#6a859b" }
                }
                Column {
                    id: form
                    width: parent.width
                    spacing: panel.height > 580 ? 11 : 6
                    Caption { text: "地图标记"; color: "#f1f8ff"; font { pixelSize: 17; bold: true } }
                    Caption {
                        text: !mapViewModel.canMark ? "只读模式" : mapViewModel.selfOnly
                            ? "半自动操作手 · 仅本机 / 3 秒" : "云台手 · 间隔至少 0.5 秒"
                    }
                    Rectangle { width: parent.width; height: 1; color: "#354857" }
                    Caption { text: "标记目标" }
                    Choice { id: targetMode; objectName: "mapTargetMode"; model: ["地图位置", "敌方机器人"] }
                    Choice {
                        id: enemy
                        objectName: "mapEnemy"
                        visible: panel.byId
                        model: panel.robotNumbers.map(n => (panel.blue ? "红方 " : "蓝方 ") + n + " 号")
                    }
                    Caption {
                        visible: !panel.byId
                        objectName: "draftCoordinates"
                        color: panel.selection.x < 0 ? "#a6bbcb" : "#ffffff"
                        text: panel.selection.x < 0 ? "左键点击地图选点" :
                            "X " + panel.selection.x.toFixed(2) + "   Y " + panel.selection.y.toFixed(2) + " m"
                    }
                    Caption { text: "标记内容" }
                    Choice { id: action; objectName: "mapAction"; model: ["攻击", "防御", "警戒", "自定义字母"] }
                    Choice { id: letter; objectName: "mapLetter"; visible: action.currentIndex === 3; model: "CDEFGHIJKLNOQRSTUVWXYZ".split("") }
                    Caption { text: "发给谁" }
                    Choice {
                        id: scope
                        objectName: "mapScope"
                        enabled: !mapViewModel.selfOnly && mapViewModel.canMark
                        model: mapViewModel.selfOnly ? ["仅本机"] : ["指定己方机器人", "全队（不含哨兵）", "全队（含哨兵）"]
                    }
                    Row {
                        visible: scope.currentIndex === 0 && !mapViewModel.selfOnly && mapViewModel.canMark
                        spacing: 4
                        width: parent.width
                        Repeater {
                            model: panel.robotNumbers
                            delegate: ActionButton {
                                required property int modelData
                                readonly property int robotId: (panel.blue ? 100 : 0) + modelData
                                objectName: "recipient" + robotId
                                text: String(modelData)
                                width: (parent.width - 20) / 6
                                checked: panel.recipients.includes(robotId)
                                onClicked: {
                                    confirm.checked = false
                                    panel.recipients = checked ? panel.recipients.filter(n => n !== robotId)
                                                               : panel.recipients.concat([robotId])
                                }
                            }
                        }
                    }
                    CheckBox {
                        id: confirm
                        objectName: "mapConfirm"
                        visible: competitionMode && mapViewModel.canMark
                        contentItem: Text {
                            leftPadding: 32; color: "#ffcc77"; text: "确认向现场发送一次"
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    Row {
                        width: parent.width
                        spacing: 6
                        ActionButton {
                            objectName: "sendMapMark"
                            width: parent.width - reset.width - 6
                            accent: true
                            text: competitionMode ? "发送至现场" : "发送标记"
                            enabled: panel.ready && messagePanel.connected && mapViewModel.canMark &&
                                     (!competitionMode || confirm.checked)
                            onClicked: panel.sendDraft()
                        }
                        ActionButton { id: reset; text: "清除"; onClicked: panel.clearDraft() }
                    }
                    Caption {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: !messagePanel.connected ? "未连接 · 仅供预览" :
                            panel.feedback || (mapViewModel.canMark ? "选点后手动发送" : "当前配置不允许标记")
                        color: "#bed3e2"
                        elide: Text.ElideNone
                    }
                    Rectangle { width: parent.width; height: 1; color: "#354857" }
                    Caption { text: "最近收到"; color: "#e8f2f8"; font.weight: Font.DemiBold }
                    Caption {
                        objectName: "incomingMapMark"
                        width: parent.width
                        color: panel.latest ? "#ffda8f" : "#8ca3b5"
                        wrapMode: Text.Wrap
                        elide: Text.ElideNone
                        text: !panel.latest ? "暂无有效标记" : panel.latest.label + (panel.latest.point === undefined
                            ? " · 未知位置" : "  " + panel.latest.point.x.toFixed(2) + ", " + panel.latest.point.y.toFixed(2) + " m")
                    }
                    Rectangle { width: parent.width; height: 1; color: "#354857" }
                    Caption {
                        width: parent.width
                        visible: mapViewModel.paths.length > 0
                        text: mapViewModel.paths.map(p => p.sender + " · " + ["", "攻击", "防守", "移动"][p.intention]).join("    ")
                        color: "#64eadc"
                    }
                    Caption { text: "阵地与堡垒计时"; color: "#e8f2f8"; font.weight: Font.DemiBold }
                    Caption { visible: !mapViewModel.mechanisms.length; text: "暂无有效计时"; color: "#8ca3b5" }
                    Repeater {
                        model: mapViewModel.mechanisms
                        delegate: Caption {
                            required property string modelData
                            text: modelData
                            width: form.width
                            font.pixelSize: panel.narrow ? 12 : 13
                            color: "#c6dce7"
                        }
                    }
                }
            }
        }
    }
}
