// 用途：在同一张底图上绘制定位、前哨站、基地、路线及收到的标记。
// 开发说明：大小地图复用这个组件，点选只更新草稿，发送由地图页单独确认。
import QtQuick

Item {
    id: map
    clip: true
    property bool compact: false
    property real zoom: 1
    property point pan: Qt.point(0, 0)
    property point draft: Qt.point(-1, -1)
    readonly property bool flipped: mapViewModel.flipped
    readonly property rect field: mapGeometry.fieldRect(Qt.size(width, height), zoom, pan)
    readonly property bool loaded: baseMap.status === Image.Ready
    readonly property point cursorPosition: pointer.containsMouse
        ? mapGeometry.screenToField(Qt.point(pointer.mouseX, pointer.mouseY), field, flipped) : Qt.point(-1, -1)
    readonly property real iconSize: compact ? Math.max(12, Math.min(18, width / 19)) : Math.max(19, Math.min(32, width / 34))
    signal picked(point position)
    signal expand()
    function project(p) {
        return mapGeometry.fieldToScreen(p, field, flipped)
    }
    // 当血量文字接近建筑时让出位置，建筑数值始终可在地图下方读取。
    function clearOfRobots(x, y, w, h) {
        for (const robot of mapViewModel.robots) {
            const center = project(robot.point)
            if (Math.abs(center.x - x) < w/2 + iconSize &&
                    center.y - iconSize < y + h/2 && center.y + iconSize/2 + 30 > y - h/2)
                return false
        }
        return true
    }
    function resetView() {
        zoom = 1
        pan = Qt.point(0, 0)
    }
    function panTo(x, y) {
        const actual = mapGeometry.fieldRect(Qt.size(width, height), zoom, Qt.point(x, y))
        pan = Qt.point(actual.x + (actual.width - width) / 2, actual.y + (actual.height - height) / 2)
    }
    function zoomAt(amount, px, py) {
        const before = field
        const scale = Math.max(1, Math.min(4, zoom * amount)) / zoom
        zoom *= scale
        panTo(px + (before.x + before.width / 2 - px) * scale - width / 2,
              py + (before.y + before.height / 2 - py) * scale - height / 2)
    }
    onFlippedChanged: resetView()

    Image {
        id: baseMap
        objectName: map.compact ? "miniMapImage" : "battlefieldImage"
        x: map.field.x
        y: map.field.y
        width: map.field.width
        height: map.field.height
        rotation: map.flipped ? 180 : 0
        source: "qrc:/resources/maps/RMUC2027/battlefield.svg"
        sourceSize: Qt.size(2800, 1500)
        mipmap: true
        smooth: true
    }
    Text {
        anchors.centerIn: parent
        visible: baseMap.status === Image.Error
        text: "场地底图加载失败，已停用点选"
        color: "#ff997b"
    }
    Canvas {
        id: lines
        anchors.fill: parent
        visible: map.loaded
        property var paths: mapViewModel.paths
        onPathsChanged: requestPaint()
        onVisibleChanged: requestPaint()
        Connections {
            target: map
            function onFieldChanged() { lines.requestPaint() }
            function onFlippedChanged() { lines.requestPaint() }
        }
        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            ctx.save()
            ctx.beginPath()
            ctx.rect(map.field.x, map.field.y, map.field.width, map.field.height)
            ctx.clip()
            ctx.lineJoin = "round"
            ctx.lineCap = "round"
            for (const path of paths) {
                ctx.beginPath()
                for (let i = 0; i < path.points.length; ++i) {
                    const point = map.project(path.points[i])
                    if (i === 0) ctx.moveTo(point.x, point.y)
                    else ctx.lineTo(point.x, point.y)
                }
                ctx.strokeStyle = "#101924"
                ctx.lineWidth = map.compact ? 3 : 6
                ctx.stroke()
                ctx.strokeStyle = "#64eadc"
                ctx.lineWidth = map.compact ? 1.5 : 3
                ctx.stroke()
            }
            ctx.restore()
        }
    }
    component MapLabel: Rectangle {
        property alias text: caption.text
        property alias ink: caption.color
        radius: 4
        width: caption.implicitWidth + 10
        height: caption.implicitHeight + 5
        color: "#e509131d"
        Text {
            id: caption
            anchors.centerIn: parent
            color: "#f7fafc"
            font.pixelSize: map.width < 770 ? 11 : 13
            font.weight: Font.DemiBold
        }
    }
    Repeater {
        model: map.loaded && !map.compact && map.width > 560 ? mapViewModel.paths : []
        delegate: MapLabel {
            required property var modelData
            readonly property point end: map.project(modelData.points[49])
            x: end.x + 9
            y: end.y + 4
            visible: end.x >= 0 && end.x <= map.width && end.y >= 0 && end.y <= map.height &&
                     map.clearOfRobots(x + width/2, y + height/2, width, height)
            ink: "#71eee0"
            text: modelData.sender + " · " + ["", "攻击", "防守", "移动"][modelData.intention]
        }
    }
    Repeater {
        model: map.loaded && !map.compact && map.width > 560 ? mapViewModel.structures : []
        delegate: MapLabel {
            required property var modelData
            readonly property point center: map.project(modelData.point)
            x: center.x - width / 2
            readonly property real shift: {
                for (const dy of [0, height + 6, -height - 6, height * 2 + 10, -height * 2 - 10])
                    if (map.clearOfRobots(center.x, center.y + dy, width, height)) return dy
                return Number.NaN
            }
            y: center.y - height / 2 + (isNaN(shift) ? 0 : shift)
            visible: !isNaN(shift) && center.x >= 0 && center.x <= map.width &&
                     center.y >= 0 && center.y <= map.height
            ink: modelData.blue ? "#89cdff" : "#ff9b95"
            text: modelData.label + "  " + modelData.hp
        }
    }
    Repeater {
        model: map.loaded ? mapViewModel.robots.length : 0
        delegate: Item {
            id: dot
            required property int index
            readonly property var robot: mapViewModel.robots[index] || ({point: Qt.point(-2, -2)})
            readonly property point center: map.project(robot.point)
            readonly property color ink: robot.self ? "#52efac" : robot.blue ? "#53b7ff" : "#ff7378"
            readonly property var hp: mapViewModel.health[robot.robotId]
            x: center.x - width / 2
            y: center.y - height / 2
            width: map.iconSize
            height: width
            opacity: robot.degraded ? 0.52 : 1
            z: robot.self ? 4 : 3
            Rectangle {
                visible: !!dot.robot.highlighted || !!dot.robot.self
                anchors.centerIn: parent
                width: parent.width + (map.compact ? 5 : 10)
                height: width
                radius: width / 2
                border.color: dot.robot.self ? dot.ink : "#ffe796"
                border.width: map.compact ? 1 : 2
                color: "transparent"
            }
            Item {
                anchors.fill: parent
                visible: dot.robot.heading !== undefined
                rotation: (dot.robot.heading ?? 0) + (map.flipped ? 180 : 0)
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: -height * 0.93
                    text: "▲"
                    color: dot.ink
                    font.pixelSize: map.compact ? 10 : 16
                    style: Text.Outline
                    styleColor: "#0b1420"
                }
            }
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: dot.ink
                border.width: map.compact ? 1 : 2
                border.color: "#09131d"
                Text {
                    anchors.centerIn: parent
                    text: dot.robot.number ?? ""
                    color: "#071221"
                    font.pixelSize: Math.round(parent.width * 0.62)
                    font.bold: true
                }
            }
            MapLabel {
                visible: !map.compact && dot.hp !== undefined && map.width > 560
                anchors.horizontalCenter: parent.horizontalCenter
                y: parent.height + 6
                text: String(dot.hp ?? "")
            }
        }
    }
    Repeater {
        model: map.loaded ? mapViewModel.marks : []
        delegate: Item {
            required property var modelData
            readonly property point center: map.project(modelData.point ?? Qt.point(-2, -2))
            visible: modelData.point !== undefined
            x: center.x
            y: center.y
            z: 5
            Rectangle {
                anchors.centerIn: parent
                width: map.iconSize + 7
                height: width
                rotation: 45
                border.width: 2
                border.color: "#ffd176"
                color: "#21ffbb44"
            }
            MapLabel {
                visible: !map.compact
                x: Math.max(-parent.center.x, Math.min(map.width - width - parent.center.x, -width / 2))
                y: parent.center.y > height + map.iconSize ? -height - map.iconSize : map.iconSize
                ink: "#ffda8f"
                text: modelData.label
            }
        }
    }
    Item {
        readonly property point center: map.project(map.draft)
        x: center.x
        y: center.y
        visible: map.draft.x >= 0 && map.loaded && !map.compact
        z: 6
        Rectangle {
            width: 25; height: 25; radius: 13
            anchors.centerIn: parent
            color: "#30ffffff"
            border.color: "white"; border.width: 2
        }
        Rectangle { anchors.centerIn: parent; width: 35; height: 2; color: "white" }
        Rectangle { anchors.centerIn: parent; width: 2; height: 35; color: "white" }
    }
    MouseArea {
        id: pointer
        objectName: map.compact ? "miniMapPointer" : "mapPointer"
        anchors.fill: parent
        hoverEnabled: !map.compact
        acceptedButtons: map.compact ? Qt.LeftButton : Qt.LeftButton | Qt.RightButton
        cursorShape: map.compact ? Qt.PointingHandCursor : pressedButtons & Qt.RightButton
                     ? Qt.ClosedHandCursor : map.cursorPosition.x >= 0 ? Qt.CrossCursor : Qt.ArrowCursor
        property point dragStart
        property point dragOrigin
        onPressed: mouse => {
            dragStart = Qt.point(mouse.x, mouse.y)
            dragOrigin = map.pan
        }
        onPositionChanged: mouse => {
            if (pressedButtons & Qt.RightButton)
                map.panTo(dragOrigin.x + mouse.x - dragStart.x, dragOrigin.y + mouse.y - dragStart.y)
        }
        onClicked: mouse => {
            if (mouse.button !== Qt.LeftButton) return
            if (map.compact) { map.expand(); return }
            const point = mapGeometry.screenToField(Qt.point(mouse.x, mouse.y), map.field, map.flipped)
            if (map.loaded && point.x >= 0) map.picked(point)
        }
        onWheel: wheel => {
            if (!map.compact) map.zoomAt(Math.pow(1.2, wheel.angleDelta.y / 120), wheel.x, wheel.y)
        }
    }
}
