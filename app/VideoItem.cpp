// 用途：创建视频纹理，等比例缩放到控件内。
// 开发说明：QImage 持有共享帧直到后端用完像素，场景图节点负责释放纹理。
#include "VideoItem.h"
#include <QQuickWindow>
#include <QSGImageNode>
#include <QImage>
#include <climits>

namespace terminal::app {
VideoItem::VideoItem() {
    setFlag(ItemHasContents);
    connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow* window) {
        disconnect(swapConnection_);
        if (!window) return;
        // 渲染线程提交后通知主线程。仅统计新纹理，重绘相同画面不计数。
        swapConnection_ = connect(window, &QQuickWindow::frameSwapped, this, [this] {
            const auto number = submittedFrame_.exchange(0);
            if (!number) return;
            const auto at = std::chrono::steady_clock::now();
            QMetaObject::invokeMethod(this, [this, number, at] {
                if (presenter_) presenter_->recordPresentation(number, at);
            }, Qt::QueuedConnection);
        }, Qt::DirectConnection);
    });
}

void VideoItem::setPresenter(QObject* presenter) {
    if (presenter_ == presenter) return;
    if (presenter_) disconnect(presenter_, nullptr, this, nullptr);
    presenter_ = qobject_cast<view_models::VideoPresenter*>(presenter);
    if (presenter_)
        connect(presenter_, &view_models::VideoPresenter::videoChanged, this, &VideoItem::refreshFrame);
    refreshFrame();
    emit presenterChanged();
}

void VideoItem::refreshFrame() {
    auto frame = presenter_ ? presenter_->frame() : nullptr;
    if (frame == frame_) return;
    frame_ = std::move(frame);
    frameChanged_ = true;
    update();
}

QSGNode* VideoItem::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) {
    auto* node = static_cast<QSGImageNode*>(oldNode);
    if (frameChanged_ || boundingRect().isEmpty()) {
        delete node;
        node = nullptr;
        frameChanged_ = false;
    }
    if (!frame_ || boundingRect().isEmpty()) return nullptr;
    const auto width = frame_->widthPixels;
    const auto height = frame_->heightPixels;
    if (!node) {
        QSGTexture* texture = nullptr;
#ifdef _WIN32
        if (frame_->rgbaTexture) {
            texture = QNativeInterface::QSGD3D11Texture::fromNative(
                frame_->rgbaTexture.get(), window(), QSize(int(width), int(height)));
            if (!texture) {
                qCritical() << "Qt Quick cannot import D3D11 video texture";
                return nullptr;
            }
            // Qt 不拥有原生纹理，包装对象销毁时释放对应的 COM 引用。
            connect(texture, &QObject::destroyed, [owner = frame_->rgbaTexture] {});
        } else
#endif
        {
            if (!width || !height || width > INT_MAX || height > INT_MAX
                || frame_->pixelFormat != PixelFormat::Rgba8888 || frame_->planes.size() != 1) return nullptr;
            const auto& plane = frame_->planes.front();
            if (!plane.hasValidRange() || plane.strideBytes < std::size_t(width) * 4
                || plane.strideBytes > plane.byteCount / height) return nullptr;
            const QImage image(plane.pixelStorage->data() + plane.byteOffset, int(width), int(height),
                qsizetype(plane.strideBytes), QImage::Format_RGBA8888,
                [](void* owner) { delete static_cast<SharedVideoFrame*>(owner); }, new SharedVideoFrame(frame_));
            texture = window()->createTextureFromImage(image);
        }
        if (!texture) return nullptr;
        node = window()->createImageNode();
        node->setTexture(texture);
        node->setOwnsTexture(true);
        node->setFiltering(QSGTexture::Linear);
        submittedFrame_ = frame_->frameNumber;
    }
    QRectF target(QPointF(), QSizeF(width, height).scaled(boundingRect().size(), Qt::KeepAspectRatio));
    target.moveCenter(boundingRect().center());
    node->setRect(target);
    return node;
}
}
