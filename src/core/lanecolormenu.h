// SPDX-License-Identifier: MIT
#pragma once
#include "colorpalette.h"
#include "colorpresetpaint.h"
#include "lanecolor.h"
#include "lanetrackselection.h"
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainterPath>
#include <QPushButton>
#include <QSlider>
#include <QWidgetAction>
#include <functional>
#include <utility>

namespace Unbound {
// Native menu presentation. The caller resolves the track selection and owns
// committing the edited assignment to the project.
class LaneColorMenu : public QWidget {
  public:
    using Commit = std::function<bool(const QStringList &, std::optional<LaneColor>)>;
    static QMenu *insertAfter(QMenu &parent, QAction &trackColor, const ColorPalette &palette,
                              const LaneTrackSelection &selection, const std::optional<LaneColor> &current,
                              bool mixed, Commit commit) {
        const auto siblings = parent.actions();
        const int index = siblings.indexOf(&trackColor);
        const auto keys = selection.keys();
        if (index < 0 || keys.isEmpty() || !commit) return nullptr;
        auto submenu = new QMenu("Lane Color", &parent);
        submenu->setObjectName("openGateLaneColor");
        parent.insertMenu(siblings.value(index + 1), submenu);
        auto action = new QWidgetAction(submenu);
        action->setDefaultWidget(new LaneColorMenu(submenu, palette, current, mixed,
            [keys, commit = std::move(commit)](std::optional<LaneColor> value) {
                return commit(keys, std::move(value));
            }));
        submenu->addAction(action);
        return submenu;
    }

  private:
    class Pill : public QWidget {
      public:
        enum class Sample { Color, Texture };
        Pill(Sample sample, QWidget *owner) : QWidget(owner), sample(sample) {
            setFixedHeight(20);
            setFixedWidth(40);
            setObjectName(sample == Sample::Color ? "openGateLaneColorPill" : "openGateLaneTexturePill");
        }
        void setLane(std::optional<LaneColor> next) {
            lane = std::move(next);
            update();
        }
      protected:
        void paintEvent(QPaintEvent *) override {
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);
            const QRectF bounds = QRectF(rect()).adjusted(1, 1, -1, -1);
            QPainterPath outline;
            outline.addRoundedRect(bounds, bounds.height() / 2, bounds.height() / 2);
            painter.fillPath(outline, palette().brush(QPalette::Base));
            if (lane && lane->opacity > 0) {
                QPixmap material(size() * devicePixelRatioF());
                material.setDevicePixelRatio(devicePixelRatioF());
                material.fill(Qt::transparent);
                {
                    QPainter paint(&material);
                    if (sample == Sample::Color)
                        renderer.fill(paint, bounds, lane->appearance(), {}, false);
                    else
                        renderer.texture(paint, bounds, lane->appearance(), bounds);
                }
                painter.save();
                painter.setClipPath(outline);
                painter.setOpacity(lane->opacity / 100.0);
                painter.drawPixmap(0, 0, material);
                painter.restore();
            }
            painter.setPen(palette().color(QPalette::Mid));
            painter.drawPath(outline);
        }
      private:
        Sample sample;
        std::optional<LaneColor> lane;
        ColorPresetPaint renderer;
    };

    using Apply = std::function<bool(std::optional<LaneColor>)>;
    LaneColorMenu(QMenu *menu, const ColorPalette &palette, const std::optional<LaneColor> &current,
                  bool mixed, Apply commit)
        : QWidget(menu), commit(std::move(commit)) {
        auto fields = new QFormLayout(this);
        fields->setContentsMargins(10, 8, 10, 8);
        colorPill = new Pill(Pill::Sample::Color, this);
        texturePill = new Pill(Pill::Sample::Texture, this);
        swatches = new QComboBox(this);
        swatches->setObjectName("openGateLaneSwatch");
        if (mixed) swatches->addItem("Mixed", -2);
        swatches->addItem("None", -1);
        definitions = palette.state().presets;
        int selected = current ? definitions.indexOf(current->swatch) : -1;
        if (current && selected < 0) {
            // Preserve the saved appearance even when that swatch was removed
            // locally or the receiving computer has a different definition.
            selected = definitions.size();
            definitions.append(current->swatch);
        }
        for (int i = 0; i < definitions.size(); ++i)
            swatches->addItem(definitions[i].name, i);
        if (!mixed) swatches->setCurrentIndex(swatches->findData(selected));
        auto swatchRow = new QHBoxLayout;
        swatchRow->addWidget(colorPill);
        swatchRow->addWidget(swatches, 1);
        fields->addRow("Swatch", swatchRow);

        opacity = new QSlider(Qt::Horizontal, this);
        opacity->setObjectName("openGateLaneOpacity");
        opacity->setRange(0, 100);
        opacity->setValue(current ? current->opacity : LaneColor::defaultOpacity);
        percentage = new QLabel(this);
        auto opacityRow = new QHBoxLayout;
        opacityRow->addWidget(opacity);
        opacityRow->addWidget(percentage);
        fields->addRow("Opacity", opacityRow);

        textures = new QComboBox(this);
        textures->setObjectName("openGateLaneTexture");
        textures->addItem("From swatch", QString());
        const auto labels = ColorPreset::textureNames();
        const auto ids = ColorPreset::textures();
        for (int i = 0; i < ids.size(); ++i)
            textures->addItem(labels[i], ids[i]);
        if (current)
            textures->setCurrentIndex(textures->findData(current->textureOverride));
        auto textureRow = new QHBoxLayout;
        textureRow->addWidget(texturePill);
        textureRow->addWidget(textures, 1);
        fields->addRow("Texture", textureRow);

        apply = new QPushButton("Apply", this);
        apply->setObjectName("openGateApplyLaneColor");
        fields->addRow(apply);
        connect(swatches, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
        connect(textures, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
        connect(opacity, &QSlider::valueChanged, this, [this] { refresh(); });
        connect(apply, &QPushButton::clicked, this, [this, menu] {
            if (this->commit && this->commit(value())) {
                menu->close();
                if (auto parent = qobject_cast<QMenu *>(menu->parentWidget())) parent->close();
            }
        });
        refresh();
    }

    Apply commit;
    QVector<ColorPreset> definitions;
    Pill *colorPill, *texturePill;
    QComboBox *swatches, *textures;
    QSlider *opacity;
    QLabel *percentage;
    QPushButton *apply;

    std::optional<LaneColor> value() const {
        const auto index = swatches->currentData().toInt();
        if (index < 0) return {};
        return LaneColor{definitions.at(index), opacity->value(), textures->currentData().toString()};
    }
    void refresh() {
        const auto selection = value();
        colorPill->setLane(selection);
        texturePill->setLane(selection);
        opacity->setEnabled(bool(selection));
        textures->setEnabled(bool(selection));
        percentage->setText(QString::number(opacity->value()) + "%");
        apply->setEnabled(bool(commit) && swatches->currentData().toInt() != -2);
    }
};
} // namespace Unbound
