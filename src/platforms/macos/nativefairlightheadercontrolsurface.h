// SPDX-License-Identifier: MIT
#pragma once
#include "nativefairlightheaderartwork.h"
#include <QImage>
#include <QVBoxLayout>
#include <QWidget>

namespace Unbound {
// Lay out the shared widgets off screen and rasterize only their foreground.
// The native Fairlight header pass owns all visible pixels.
class MacNativeFairlightHeaderControlSurface final : public QWidget {
  public:
    explicit MacNativeFairlightHeaderControlSurface(QWidget &parent) : QWidget(&parent) {
        hide();
    }

    void attach(QWidget &controls) {
        auto layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(&controls);
    }

    QImage renderControls() {
        ensurePolished();
        layout()->activate();
        QImage raster(size(), QImage::Format_ARGB32_Premultiplied);
        if (!raster.isNull()) {
            raster.fill(Qt::transparent);
            render(&raster, QPoint(), QRegion(), QWidget::DrawChildren);
        }
        return raster;
    }
};
} // namespace Unbound
