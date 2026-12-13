// SPDX-License-Identifier: MIT
#pragma once
#include "colorpalette.h"
#include "lanecolormetadata.h"
#include "lanecolorpaint.h"
#include "lanetrackselection.h"
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainterPath>
#include <QSlider>
#include <QWidgetAction>
#include <functional>
#include <utility>

namespace Unbound {
// Native menu presentation. The caller resolves the track selection and owns
// committing the edited assignment to the project.
class LaneColorMenu : public QWidget {
  public:
    struct Hooks {
        std::function<bool()> current;
        std::function<void()> changed;
        std::function<void(const LaneColor &)> preview;
        std::function<void()> openManager;
    };

    static QMenu *insertAfter(QMenu &parent, QAction &trackColor, const ColorPalette &palette,
                              const LaneTrackSelection &selection, LaneColorMetadata metadata,
                              Hooks hooks = {}) {
        for (auto menu : parent.findChildren<QMenu *>("openGateLaneColor", Qt::FindDirectChildrenOnly)) {
            parent.removeAction(menu->menuAction());
            menu->hide();
            menu->deleteLater();
        }
        const auto siblings = parent.actions();
        const int index = siblings.indexOf(&trackColor);
        const auto keys = selection.keys();
        if (index < 0 || keys.isEmpty()) return nullptr;
        const auto initial = metadata.inspect(keys);
        if (!initial) return nullptr;
        auto submenu = new QMenu("Lane Color", &parent);
        submenu->setObjectName("openGateLaneColor");
        parent.insertMenu(siblings.value(index + 1), submenu);
        if (hooks.openManager) {
            auto manager = submenu->addAction(tr("Color Manager…"));
            manager->setObjectName("openGateLaneColorManager");
            connect(manager, &QAction::triggered, submenu, std::move(hooks.openManager));
        }
        auto clear = submenu->addAction(tr("None"));
        clear->setObjectName("openGateLaneColorNone");
        submenu->addSeparator();
        auto controls = new LaneColorMenu(submenu, palette, initial->color, initial->mixed,
            [keys, metadata = std::move(metadata), current = std::move(hooks.current),
             changed = hooks.changed](std::optional<LaneColor> value) {
                if (current && !current()) return false;
                const bool saved = metadata.apply(keys, value);
                if (changed) changed();
                return saved;
            }, std::move(hooks.preview), hooks.changed);
        connect(clear, &QAction::triggered, controls, [controls] { controls->clearColor(); });
        auto action = new QWidgetAction(submenu);
        action->setDefaultWidget(controls);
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
            if (lane) {
                painter.save();
                painter.setClipPath(outline);
                renderer.draw(painter, bounds, bounds, *lane,
                    sample == Sample::Color ? LaneColorPaint::Material::Color : LaneColorPaint::Material::Texture);
                painter.restore();
            }
            painter.setPen(palette().color(QPalette::Mid));
            painter.drawPath(outline);
        }
      private:
        Sample sample;
        std::optional<LaneColor> lane;
        LaneColorPaint renderer;
    };

    using Apply = std::function<bool(std::optional<LaneColor>)>;
    LaneColorMenu(QMenu *menu, const ColorPalette &palette, const std::optional<LaneColor> &current,
                  bool mixed, Apply commit, std::function<void(const LaneColor &)> preview,
                  std::function<void()> restore)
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

        textureScale = new QSlider(Qt::Horizontal, this);
        textureScale->setObjectName("openGateLaneTextureScale");
        textureScale->setRange(LaneColor::minimumTextureScale, LaneColor::maximumTextureScale);
        textureScale->setValue(current ? current->textureScale : LaneColor::defaultTextureScale);
        scalePercentage = new QLabel(this);
        auto scaleRow = new QHBoxLayout;
        scaleRow->addWidget(textureScale, 1);
        scaleRow->addWidget(scalePercentage);
        fields->addRow("Texture scale", scaleRow);

        status = new QLabel(this);
        status->hide();
        fields->addRow(status);
        connect(swatches, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { save(); });
        connect(textures, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { save(); });
        for (auto slider : {opacity, textureScale}) {
            slider->setTracking(false);
            connect(slider, &QSlider::valueChanged, this, [this] { save(); });
            connect(slider, &QSlider::sliderMoved, this, [this, preview](int) {
                const auto paint = refresh();
                if (paint && preview) {
                    previewing = true;
                    preview(*paint);
                }
            });
            connect(slider, &QSlider::sliderReleased, this, [this, restore, slider] {
                if (previewing && slider->sliderPosition() == slider->value()) {
                    previewing = false;
                    if (restore) restore();
                }
            });
        }
        connect(menu, &QMenu::aboutToHide, this, [this, restore] {
            if (previewing) {
                previewing = false;
                if (restore) restore();
            }
        });
        refresh();
    }

    Apply commit;
    QVector<ColorPreset> definitions;
    Pill *colorPill, *texturePill;
    QComboBox *swatches, *textures;
    QSlider *opacity, *textureScale;
    QLabel *percentage, *scalePercentage, *status;
    bool previewing = false;

    std::optional<LaneColor> value() const {
        const auto index = swatches->currentData().toInt();
        if (index < 0) return {};
        return LaneColor{definitions.at(index), opacity->sliderPosition(),
            textures->currentData().toString(), textureScale->sliderPosition()};
    }
    void clearColor() {
        const auto none = swatches->findData(-1);
        if (swatches->currentIndex() == none)
            save();
        else
            swatches->setCurrentIndex(none);
    }
    void save() {
        previewing = false;
        const auto selection = refresh();
        if (swatches->currentData().toInt() == -2) return;
        status->setText(tr("Couldn’t save lane color"));
        status->setVisible(!commit || !commit(selection));
    }
    std::optional<LaneColor> refresh() {
        const auto selection = value();
        colorPill->setLane(selection);
        texturePill->setLane(selection);
        opacity->setEnabled(bool(selection));
        textures->setEnabled(bool(selection));
        textureScale->setEnabled(selection && selection->appearance().texture != "flat");
        percentage->setText(QString::number(opacity->sliderPosition()) + "%");
        scalePercentage->setText(QString::number(textureScale->sliderPosition()) + "%");
        return selection;
    }
};
} // namespace Unbound
