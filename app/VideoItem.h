// 用途：把展示模型提供的 RGBA 画面交给 Qt Quick。
// 开发说明：主线程更新帧引用，纹理仅在场景图同步阶段操作。
#pragma once
#include "terminal/view_models/VideoPresenter.h"
#include <QQuickItem>
#include <QPointer>
#include <atomic>

namespace terminal::app {
class VideoItem : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QObject* presenter READ presenter WRITE setPresenter NOTIFY presenterChanged)
public:
    VideoItem();
    QObject* presenter() const { return presenter_; }
    void setPresenter(QObject* presenter);
signals:
    void presenterChanged();
protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) override;
private:
    void refreshFrame();
    QPointer<view_models::VideoPresenter> presenter_;
    SharedVideoFrame frame_;
    bool frameChanged_ = false;
    std::atomic<std::uint64_t> submittedFrame_{0};
    QMetaObject::Connection swapConnection_;
};
}
