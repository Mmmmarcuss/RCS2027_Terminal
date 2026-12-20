// 用途：将数据状态文字显示在卡片中。
// 开发说明：组件不自行计时，状态由展示模型提供。
import QtQuick

Text {
    required property string statusText
    objectName: "freshnessLabel"
    text: statusText
    font.pixelSize: 17
    color: statusText === "有效" ? "#71e1bb" : "#ffcc84"
}
