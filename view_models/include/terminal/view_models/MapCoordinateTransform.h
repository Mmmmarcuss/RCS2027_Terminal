// 用途：大小地图共用的场地米坐标和窗口像素坐标换算。
// 开发说明：底图、图标、路径和点选必须传入同一个绘制矩形和同一个视角。
#pragma once
#include <QObject>
#include <QRectF>

namespace terminal::view_models {
class MapCoordinateTransform final : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE QRectF fieldRect(QSizeF viewport, double zoom, QPointF pan) const;
    Q_INVOKABLE QPointF fieldToScreen(QPointF meters, QRectF field, bool flipped) const;
    // 点在黑边或窗口未完成布局时返回 (-1,-1)，不能把无效点击吸附到边界。
    Q_INVOKABLE QPointF screenToField(QPointF pixel, QRectF field, bool flipped) const;
};
}
