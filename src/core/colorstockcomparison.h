// SPDX-License-Identifier: MIT
#pragma once
#include "clipcolorfallback.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QWidget>

namespace Unbound {
// Show the same automatic Resolve fallback that clip assignment calculates.
class ColorStockComparison : public QWidget {
  public:
    explicit ColorStockComparison(QWidget *owner = nullptr) : QWidget(owner) {
        auto layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        layout->addWidget(new QLabel("Nearest Resolve color"));
        name = new QLabel;
        name->setObjectName("openGateStockColorComparison");
        layout->addWidget(name, 1);
    }

    QPair<QColor, QString> setPreset(const ColorPreset &preset) {
        const auto nearest = ClipColorFallback::nearest(preset);
        name->setText(nearest);
        for (const auto &entry : clipColorStockReferences())
            if (entry.first == nearest) return {QColor(entry.second), nearest};
        return {};
    }

    void clear() { name->clear(); }

  private:
    QLabel *name;
};
} // namespace Unbound
