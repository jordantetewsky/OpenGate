// SPDX-License-Identifier: MIT
#pragma once
#include "colorpalette.h"
#include "lanecolormetadata.h"
#include "lanecolorpaint.h"
#include "lanetrackselection.h"
#include "menuactioncolorswatch.h"
#include <QAbstractButton>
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
        if (index < 0) return nullptr;
        auto submenu = new QMenu("Lane Color", &parent);
        auto controls = createControls(*submenu, palette, selection, std::move(metadata), hooks);
        if (!controls) {
            delete submenu;
            return nullptr;
        }
        submenu->setObjectName("openGateLaneColor");
        parent.insertMenu(siblings.value(index + 1), submenu);
        controls->addChoices(*submenu, hooks.openManager);
        submenu->addSeparator();
        auto action = new QWidgetAction(submenu);
        action->setDefaultWidget(controls);
        submenu->addAction(action);
        return submenu;
    }

    static LaneColorMenu *createControls(QWidget &parent, const ColorPalette &palette,
                                         const LaneTrackSelection &selection, LaneColorMetadata metadata,
                                         Hooks hooks = {}) {
        const auto keys = selection.keys();
        const auto initial = metadata.inspect(keys);
        if (!initial) return nullptr;
        auto controls = new LaneColorMenu(&parent, palette, initial->color, initial->mixed, keys.size(),
            [keys, metadata = std::move(metadata), current = std::move(hooks.current),
             changed = hooks.changed](std::optional<LaneColor> value) {
                if (current && !current()) return false;
                const bool saved = metadata.apply(keys, value);
                if (changed) changed();
                return saved;
            }, std::move(hooks.preview), hooks.changed);
        connect(controls->colorPill, &QAbstractButton::clicked, controls,
            [controls, openManager = std::move(hooks.openManager)] {
                auto picker = new QMenu(controls->colorPill);
                connect(picker, &QMenu::aboutToHide, picker, &QObject::deleteLater);
                picker->setObjectName("openGateLanePillMenu");
                controls->addChoices(*picker, openManager);
                picker->popup(controls->colorPill->mapToGlobal(QPoint(0, controls->colorPill->height())));
            });
        return controls;
    }

  private:
    class Pill : public QAbstractButton {
      public:
        enum class Sample { Color, Texture };
        Pill(Sample sample, QWidget *owner) : QAbstractButton(owner), sample(sample) {
            setFixedHeight(20);
            setFixedWidth(40);
            setAccessibleName(sample == Sample::Color ? tr("Choose lane color") : tr("Lane texture"));
            setAttribute(Qt::WA_TransparentForMouseEvents, sample == Sample::Texture);
            if (sample == Sample::Texture) setFocusPolicy(Qt::NoFocus);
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
    LaneColorMenu(QWidget *parent, const ColorPalette &palette, const std::optional<LaneColor> &current,
                  bool mixed, int targetCount, Apply commit, std::function<void(const LaneColor &)> preview,
                  std::function<void()> restore)
        : QWidget(parent), commit(std::move(commit)), targetCount(targetCount) {
        const bool inlineHeader = !qobject_cast<QMenu *>(parent);
        auto fields = new QFormLayout(this);
        if (inlineHeader)
            fields->setContentsMargins(0, 0, 0, 0);
        else
            fields->setContentsMargins(10, 8, 10, 8);
        colorPill = new Pill(Pill::Sample::Color, this);
        texturePill = new Pill(Pill::Sample::Texture, this);
        swatchName = new QLabel(this);
        swatchName->setObjectName("openGateLaneSwatchName");
        definitions = palette.state().presets;
        selectedSwatch = current ? definitions.indexOf(current->swatch) : -1;
        if (current && selectedSwatch < 0) {
            selectedSwatch = definitions.size();
            definitions.append(current->swatch);
        }
        if (mixed) selectedSwatch = -2;
        auto swatchRow = new QHBoxLayout;
        swatchRow->addWidget(colorPill);
        if (inlineHeader) swatchName->hide();
        else swatchRow->addWidget(swatchName, 1);

        opacity = new QSlider(Qt::Horizontal, this);
        opacity->setObjectName("openGateLaneOpacity");
        opacity->setRange(0, 100);
        opacity->setValue(current ? current->opacity : LaneColor::defaultOpacity);
        percentage = new QLabel(this);
        auto opacityRow = new QHBoxLayout;
        opacityRow->addWidget(opacity);
        opacityRow->addWidget(percentage);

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

        textureScale = new QSlider(Qt::Horizontal, this);
        textureScale->setObjectName("openGateLaneTextureScale");
        textureScale->setRange(LaneColor::minimumTextureScale, LaneColor::maximumTextureScale);
        textureScale->setValue(current ? current->textureScale : LaneColor::defaultTextureScale);
        scalePercentage = new QLabel(this);
        auto scaleRow = new QHBoxLayout;
        scaleRow->addWidget(textureScale, 1);
        scaleRow->addWidget(scalePercentage);
        if (inlineHeader) {
            opacity->setAccessibleName(tr("Lane opacity"));
            textureScale->setAccessibleName(tr("Lane texture scale"));
            textures->setAccessibleName(tr("Lane texture"));
            textures->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            textures->setMinimumContentsLength(6);
            swatchRow->addLayout(opacityRow, 1);
            textureRow->addLayout(scaleRow, 1);
            fields->addRow(swatchRow);
            fields->addRow(textureRow);
        } else {
            fields->addRow("Swatch", swatchRow);
            fields->addRow("Opacity", opacityRow);
            fields->addRow("Texture", textureRow);
            fields->addRow("Texture scale", scaleRow);
        }

        status = new QLabel(this);
        status->hide();
        fields->addRow(status);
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
        if (auto menu = qobject_cast<QMenu *>(parent))
            connect(menu, &QMenu::aboutToHide, this, [this, restore] {
                if (previewing) {
                    previewing = false;
                    if (restore) restore();
                }
            });
        refresh();
    }

    Apply commit;
    int targetCount = 0;
    QVector<ColorPreset> definitions;
    Pill *colorPill, *texturePill;
    QComboBox *textures;
    int selectedSwatch = -1;
    QLabel *swatchName;
    QSlider *opacity, *textureScale;
    QLabel *percentage, *scalePercentage, *status;
    bool previewing = false;

    std::optional<LaneColor> value() const {
        if (selectedSwatch < 0) return {};
        return LaneColor{definitions.at(selectedSwatch), opacity->sliderPosition(),
            textures->currentData().toString(), textureScale->sliderPosition()};
    }
    void addChoices(QMenu &menu, const std::function<void()> &openManager) {
        if (openManager) {
            auto manager = menu.addAction(tr("Color Manager…"));
            manager->setObjectName("openGateLaneColorManager");
            connect(manager, &QAction::triggered, this, openManager);
        }
        auto none = menu.addAction(tr("None"));
        none->setObjectName("openGateLaneColorNone");
        none->setCheckable(true);
        none->setChecked(selectedSwatch == -1);
        connect(none, &QAction::triggered, this, [this] { select(-1); });
        if (definitions.isEmpty()) return;
        if (targetCount > 1)
            menu.addSection(tr("%n selected tracks", nullptr, targetCount));
        else
            menu.addSeparator();
        for (int index = 0; index < definitions.size(); ++index) {
            const auto &definition = definitions.at(index);
            auto swatch = menu.addAction(definition.name);
            swatch->setProperty("openGateLaneSwatchId", definition.id);
            swatch->setCheckable(true);
            swatch->setChecked(selectedSwatch == index);
            new MenuActionColorSwatch(&menu, swatch, definition);
            connect(swatch, &QAction::triggered, this, [this, index] { select(index); });
        }
    }

    void select(int index) {
        selectedSwatch = index;
        save();
    }
    void save() {
        previewing = false;
        const auto selection = refresh();
        if (selectedSwatch == -2) return;
        status->setText(tr("Couldn’t save lane color"));
        status->setVisible(!commit || !commit(selection));
    }
    std::optional<LaneColor> refresh() {
        const auto selection = value();
        swatchName->setText(selection ? selection->swatch.name :
                            selectedSwatch == -2 ? tr("Mixed") : tr("None"));
        colorPill->setToolTip(swatchName->text());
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
