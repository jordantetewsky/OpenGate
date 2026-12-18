// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractButton>
#include <QApplication>
#include <QMouseEvent>
#include <QPointer>
#include <QSlider>
#include <QWidget>
#include <functional>

namespace Unbound {
// Route a mouse gesture on a painted row to its offscreen Qt control.
class MacNativeFairlightHeaderInput {
  public:
    using Hit = std::function<QWidget *(QPoint)>;

    bool handle(QWidget &surface, QMouseEvent &event, const Hit &hit) {
        const bool press = event.type() == QEvent::MouseButtonPress ||
                           event.type() == QEvent::MouseButtonDblClick;
        const bool release = event.type() == QEvent::MouseButtonRelease;
        if ((press || release) && event.button() != Qt::LeftButton) return false;
        if (!press && !release && !pressed) return false;

        if (press) pressed = hit(event.pos());
        const auto target = pressed;
        if (!target) return false;
        if (release) pressed.clear();
        const QPointF local = event.localPos() - target->mapTo(&surface, QPoint());
        QMouseEvent mapped(event.type(), local, event.windowPos(), event.screenPos(),
            event.button(), event.buttons(), event.modifiers(), event.source());
        QApplication::sendEvent(target, &mapped);
        return true;
    }

    void cancel() {
        if (auto slider = qobject_cast<QSlider *>(pressed.data())) {
            if (slider->isSliderDown()) {
                slider->setSliderPosition(slider->value());
                slider->setSliderDown(false);
            }
        }
        if (auto button = qobject_cast<QAbstractButton *>(pressed.data()))
            button->setDown(false);
        pressed.clear();
    }

    void cancelFor(QWidget &host) {
        if (pressed && host.isAncestorOf(pressed)) cancel();
    }

  private:
    QPointer<QWidget> pressed;
};
} // namespace Unbound
