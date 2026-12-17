// SPDX-License-Identifier: MIT
#pragma once
#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>
#include <QWidget>

namespace Unbound {
// Give the controls their own opaque surface above Resolve's GPU track headers.
class MacNativeFairlightHeaderControlSurface final : public QWidget {
  public:
    explicit MacNativeFairlightHeaderControlSurface(QWidget &parent) : QWidget(&parent) {
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
        setAttribute(Qt::WA_OpaquePaintEvent);
    }

    void attach(QWidget &controls) {
        auto layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(&controls);
    }

  protected:
    void paintEvent(QPaintEvent *event) override {
        auto background = palette().color(QPalette::Window);
        background.setAlpha(255);
        QPainter painter(this);
        painter.fillRect(event->rect(), background);
    }
};
} // namespace Unbound
