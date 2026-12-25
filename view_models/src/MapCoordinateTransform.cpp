// 用途：等比例缩放，限定拖动范围，支持双方视角的正反向换算。
// 开发说明：场地原点在红方补给区侧，屏幕的纵坐标向下递增。
#include "terminal/view_models/MapCoordinateTransform.h"
#include "terminal/MapTypes.h"
#include <algorithm>

namespace terminal::view_models {
QRectF MapCoordinateTransform::fieldRect(QSizeF viewport, double zoom, QPointF pan) const {
    if (viewport.isEmpty() || !std::isfinite(zoom)) return {};
    const double scale = std::min(viewport.width()/arena::width, viewport.height()/arena::height)
                       * std::clamp(zoom, 1.0, 4.0);
    const QSizeF size(arena::width * scale, arena::height * scale);
    auto origin = [](double available, double length, double offset) {
        const double gap = available - length;
        return gap >= 0 ? gap/2 : std::clamp(gap/2 + offset, gap, 0.0);
    };
    return {QPointF(origin(viewport.width(),size.width(),pan.x()),
                    origin(viewport.height(),size.height(),pan.y())), size};
}
QPointF MapCoordinateTransform::fieldToScreen(QPointF m, QRectF field, bool flipped) const {
    const double x = m.x()/arena::width, y = m.y()/arena::height;
    return {field.left() + (flipped ? 1-x : x)*field.width(),
            field.top() + (flipped ? y : 1-y)*field.height()};
}
QPointF MapCoordinateTransform::screenToField(QPointF pixel, QRectF field, bool flipped) const {
    if (field.isEmpty() || !field.contains(pixel)) return {-1,-1};
    double x = std::clamp((pixel.x()-field.left())/field.width(),0.0,1.0);
    double y = std::clamp((pixel.y()-field.top())/field.height(),0.0,1.0);
    return {(flipped ? 1-x : x)*arena::width,(flipped ? y : 1-y)*arena::height};
}
}
