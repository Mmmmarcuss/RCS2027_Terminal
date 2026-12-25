// 用途：在同一页面展示 12 项机器人动态数据。
// 开发说明：字段名与 RobotDynamicSnapshot 一致，按窗口宽度排列。
import QtQuick

Item {
    Text {
        id: robotTitle
        text: boundRobotId ? boundRobotId + " 号机器人" : "未绑定机器人"
        color: "#d8e8f6"
        font { pixelSize: 21; bold: true }
    }
    Text {
        anchors { right: parent.right; verticalCenter: robotTitle.verticalCenter }
        text: competitionMode ? "裁判系统" : simulationEnabled ? "本机 MQTT 模拟器" : "离线预览 · 使用 --simulate 接收数据"
        color: "#a3bad0"
        font.pixelSize: 15
    }

    component StatusTile: Rectangle {
        required property string fieldName
        required property string label
        readonly property var field: robotViewModel.dynamicFields[fieldName]
        readonly property bool isHealth: fieldName === "currentHealth"
        width: (parent.width - (parent.columns - 1) * parent.spacing) / parent.columns
        height: (parent.height - (12 / parent.columns - 1) * parent.spacing) / (12 / parent.columns)
        color: isHealth ? "#163e47" : "#1b2a3b"
        radius: 10
        Text {
            anchors { left: parent.left; top: parent.top; margins: 14 }
            text: parent.label
            font.pixelSize: 15
            color: "#bbcede"
        }
        DataFreshnessBadge {
            objectName: parent.isHealth ? "freshnessLabel" : parent.fieldName + "Status"
            anchors { top: parent.top; right: parent.right; margins: 14 }
            statusText: parent.field.statusText
            font.pixelSize: 14
        }
        Text {
            objectName: parent.isHealth ? "healthLabel" : parent.fieldName + "Label"
            anchors { left: parent.left; right: parent.right; top: parent.top; bottom: parent.bottom
                      leftMargin: 14; rightMargin: 14; topMargin: 36; bottomMargin: 6 }
            text: parent.field.valueText
            verticalAlignment: Text.AlignVCenter
            color: parent.field.statusText === "有效" ? "#ffffff" : "#a7b7c9"
            font { pixelSize: 36; bold: true }
            fontSizeMode: Text.Fit
            minimumPixelSize: 13
        }
    }

    Grid {
        anchors { top: robotTitle.bottom; topMargin: 18; left: parent.left; right: parent.right; bottom: parent.bottom }
        columns: width >= 900 ? 4 : 3
        spacing: 12
        StatusTile { fieldName: "currentHealth"; label: "当前血量" }
        StatusTile { fieldName: "currentHeat"; label: "当前热量" }
        StatusTile { fieldName: "lastProjectileFireRate"; label: "上一次弹丸射速" }
        StatusTile { fieldName: "currentBufferEnergy"; label: "当前缓冲能量" }
        StatusTile { fieldName: "currentExperience"; label: "当前经验值" }
        StatusTile { fieldName: "experienceForUpgrade"; label: "升级还需经验" }
        StatusTile { fieldName: "totalProjectilesFired"; label: "累计已发弹量" }
        StatusTile { fieldName: "remainingAmmo"; label: "剩余允许发弹量" }
        StatusTile { fieldName: "isOutOfCombat"; label: "是否处于脱战状态" }
        StatusTile { fieldName: "outOfCombatCountdown"; label: "脱战倒计时" }
        StatusTile { fieldName: "canRemoteHeal"; label: "可远程补血" }
        StatusTile { fieldName: "canRemoteAmmo"; label: "可远程补弹" }
    }
}
