// SPDX-License-Identifier: MIT
#pragma once
#include "colorpalette.h"
#include "colorpresetmenu.h"
#include "lanecolormetadata.h"
#include "lanecolorpaint.h"
#include "lanetrackselection.h"
#include "menuactioncolorswatch.h"
#include "menuoverflowscroll.h"
#include <QAbstractButton>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainterPath>
#include <QSignalBlocker>
#include <QSlider>
#include <QWidgetAction>
#include <algorithm>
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
        std::function<void(const LaneColorMetadata::Edit &)> preview;
        std::function<void()> openManager;
        std::function<bool(const QString &)> editable;
        std::function<void()> clearSelection;
    };

    static QMenu *insertAfter(QMenu &parent, QAction &trackColor, const ColorPalette &palette,
                              const LaneTrackSelection &selection, LaneColorMetadata metadata,
                              Hooks hooks = {}) {
        return insertAfter(parent, &trackColor, palette, selection, std::move(metadata), std::move(hooks));
    }

    static QMenu *insertAfter(QMenu &parent, QAction *trackColor, const ColorPalette &palette,
                              const LaneTrackSelection &selection, LaneColorMetadata metadata,
                              Hooks hooks = {}) {
        for (auto menu : parent.findChildren<QMenu *>("openGateLaneColor", Qt::FindDirectChildrenOnly)) {
            parent.removeAction(menu->menuAction());
            menu->hide();
            menu->deleteLater();
        }
        for (auto action : parent.findChildren<QAction *>("openGateClearTrackSelection", Qt::FindDirectChildrenOnly)) {
            parent.removeAction(action);
            action->deleteLater();
        }
        const auto siblings = parent.actions();
        const int index = trackColor ? siblings.indexOf(trackColor) : -1;
        if (trackColor && index < 0) return nullptr;
        const auto before = siblings.value(index + 1);
        auto submenu = new QMenu("Lane Color", &parent);
        auto controls = createControls(*submenu, palette, selection, metadata, hooks);
        if (!controls) {
            delete submenu;
            return nullptr;
        }
        submenu->setObjectName("openGateLaneColor");
        submenu->setProperty("openGateLanePicker", true);
        parent.insertMenu(before, submenu);
        if (hooks.clearSelection) {
            auto clear = new QAction(tr("Clear Track Selection"), &parent);
            clear->setObjectName("openGateClearTrackSelection");
            connect(clear, &QAction::triggered, &parent, hooks.clearSelection);
            parent.insertAction(before, clear);
        }
        controls->addChoices(*submenu, hooks.openManager);
        const auto keys = selection.keys();
        if (keys.size() == 1 && (!hooks.editable || hooks.editable(keys.first()))) {
            const auto target = metadata.inspect(keys);
            const auto unmatched = target && !target->hasPaint
                ? metadata.unmatchedTints() : QVector<LaneColorMetadata::UnmatchedTint>{};
            if (!unmatched.isEmpty()) {
                auto recovery = submenu->addMenu(tr("Restore Unmatched Tint"));
                for (const auto &entry : unmatched) {
                    auto action = recovery->addAction(tr("%1 · %2").arg(entry.label, entry.color.swatch.name));
                    connect(action, &QAction::triggered, recovery, [metadata, hooks, entry, key = keys.first()] {
                        if ((hooks.current && !hooks.current()) || (hooks.editable && !hooks.editable(key)))
                            return;
                        if (metadata.restoreUnmatched(entry.key, key) && hooks.changed) hooks.changed();
                    });
                }
            }
        }
        submenu->addSeparator();
        connect(submenu, &QMenu::aboutToHide, controls, [controls] { controls->cancelPreview(); });
        auto action = new QWidgetAction(submenu);
        action->setDefaultWidget(controls);
        submenu->addAction(action);
        return submenu;
    }

    static LaneColorMenu *createControls(QWidget &parent, const ColorPalette &palette,
                                         const LaneTrackSelection &selection, LaneColorMetadata metadata,
                                         Hooks hooks = {}, const QString &displayKey = {}) {
        const auto keys = selection.keys();
        const auto inspect = [keys, displayKey, metadata]() -> std::optional<LaneColorMetadata::Selection> {
            auto state = metadata.inspect(keys);
            if (!state || displayKey.isEmpty()) return state;
            const auto display = metadata.inspect({displayKey});
            if (!display) return {};
            state->color = display->color;
            state->mixed = false;
            return state;
        };
        const auto initial = inspect();
        if (!initial) return nullptr;
        const auto writable = [keys, displayKey, editable = hooks.editable] {
            if (!editable) return keys;
            if (!displayKey.isEmpty() && !editable(displayKey)) return QStringList{};
            QStringList result;
            for (const auto &key : keys)
                if (editable(key)) result.append(key);
            return result;
        };
        auto controls = new LaneColorMenu(&parent, palette, *initial, keys.size(), writable().size(),
            [writable, metadata = std::move(metadata), current = std::move(hooks.current),
             changed = hooks.changed](const LaneColorMetadata::Edit &edit) {
                if (current && !current()) return false;
                const auto targets = writable();
                const bool saved = !targets.isEmpty() && metadata.transform(targets, edit);
                if (changed) changed();
                return saved;
            }, std::move(hooks.preview), hooks.changed);
        controls->inspect = inspect;
        connect(controls->colorPill, &QAbstractButton::clicked, controls,
            [controls, openManager = std::move(hooks.openManager)] {
                controls->reload();
                auto picker = new QMenu(controls->colorPill);
                connect(picker, &QMenu::aboutToHide, picker, &QObject::deleteLater);
                picker->setObjectName("openGateLanePillMenu");
                picker->setProperty("openGateLanePicker", true);
                controls->addChoices(*picker, openManager);
                picker->popup(controls->colorPill->mapToGlobal(QPoint(0, controls->colorPill->height())));
            });
        return controls;
    }

    void reload() {
        if (!inspect || opacity->isSliderDown() || textureScale->isSliderDown()) return;
        const auto state = inspect();
        if (!state) return;
        hasPaint = state->hasPaint;
        hasTexture = state->hasTexture;
        readAppearance(*state);
        refresh();
    }

  private:
    class Pill : public QAbstractButton {
      public:
        enum class Sample { Color, Texture };
        Pill(Sample sample, QWidget *owner) : QAbstractButton(owner), sample(sample) {
            setFixedHeight(20);
            setFixedWidth(40);
            setAccessibleName(sample == Sample::Color ? tr("Choose lane color") : tr("Choose lane texture"));
            setFocusPolicy(Qt::StrongFocus);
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
            const auto base = palette().color(QPalette::Base);
            const auto text = palette().color(QPalette::Text);
            const auto fill = !lane && isEnabled()
                ? QColor::fromRgbF(base.redF() * .65 + text.redF() * .35,
                                   base.greenF() * .65 + text.greenF() * .35,
                                   base.blueF() * .65 + text.blueF() * .35)
                : base;
            painter.fillPath(outline, fill);
            if (lane) {
                painter.save();
                painter.setClipPath(outline);
                renderer.draw(painter, bounds, bounds, *lane,
                    sample == Sample::Color ? LaneColorPaint::Material::Color : LaneColorPaint::Material::Texture);
                painter.restore();
            }
            painter.setPen(hasFocus() ? palette().color(QPalette::Highlight) : palette().color(QPalette::Mid));
            painter.drawPath(outline);
        }
      private:
        Sample sample;
        std::optional<LaneColor> lane;
        LaneColorPaint renderer;
    };

    using Apply = std::function<bool(const LaneColorMetadata::Edit &)>;
    LaneColorMenu(QWidget *parent, const ColorPalette &palette, const LaneColorMetadata::Selection &initial,
                  int targetCount, int editableCount, Apply commit, std::function<void(const LaneColorMetadata::Edit &)> preview,
                  std::function<void()> restore)
        : QWidget(parent), commit(std::move(commit)), restore(std::move(restore)),
          paletteModel(&palette), paletteLifetime(palette.lifetime()), targetCount(targetCount), editableCount(editableCount),
          hasPaint(initial.hasPaint), hasTexture(initial.hasTexture) {
        const auto &current = initial.color;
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
        auto swatchRow = new QHBoxLayout;
        swatchRow->addWidget(colorPill);
        if (inlineHeader) swatchName->hide();
        else swatchRow->addWidget(swatchName, 1);

        opacity = new QSlider(Qt::Horizontal, this);
        opacity->setObjectName("openGateLaneOpacity");
        opacity->setRange(0, 100);
        opacity->setValue(current ? current->opacity : LaneColor::defaultOpacity);
        percentage = new QLabel(this);
        percentage->setFixedWidth(percentage->fontMetrics().horizontalAdvance("100%"));
        percentage->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        auto opacityRow = new QHBoxLayout;
        opacityRow->addWidget(opacity);
        opacityRow->addWidget(percentage);

        auto textureRow = new QHBoxLayout;
        textureRow->addWidget(texturePill);
        connect(texturePill, &QAbstractButton::clicked, this, [this] { openTexturePicker(); });

        textureScale = new QSlider(Qt::Horizontal, this);
        textureScale->setObjectName("openGateLaneTextureScale");
        textureScale->setRange(LaneColor::minimumTextureScale, LaneColor::maximumTextureScale);
        textureScale->setValue(current ? current->textureScale : LaneColor::defaultTextureScale);
        scalePercentage = new QLabel(this);
        scalePercentage->setFixedWidth(scalePercentage->fontMetrics().horizontalAdvance("400%"));
        scalePercentage->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        auto scaleRow = new QHBoxLayout;
        scaleRow->addWidget(textureScale, 1);
        scaleRow->addWidget(scalePercentage);
        if (inlineHeader) {
            opacity->setAccessibleName(tr("Lane opacity"));
            textureScale->setAccessibleName(tr("Lane texture scale"));
            swatchRow->addLayout(opacityRow, 1);
            textureRow->addLayout(scaleRow, 1);
            fields->addRow(swatchRow);
            fields->addRow(textureRow);
        } else {
            fields->addRow("Swatch", swatchRow);
            fields->addRow("Opacity", opacityRow);
            fields->addRow("Texture", textureRow);
            textureRow->addLayout(scaleRow, 1);
        }

        status = new QLabel(this);
        status->hide();
        fields->addRow(status);
        for (auto slider : {opacity, textureScale}) {
            slider->setTracking(false);
            const bool changeOpacity = slider == opacity;
            connect(slider, &QSlider::valueChanged, this, [this, changeOpacity](int value) {
                save(sliderEdit(changeOpacity, value));
            });
            connect(slider, &QSlider::sliderMoved, this, [this, preview, changeOpacity](int value) {
                auto label = changeOpacity ? percentage : scalePercentage;
                label->setText(QString::number(value) + "%");
                if (preview) {
                    previewing = true;
                    preview(sliderEdit(changeOpacity, value));
                }
            });
            connect(slider, &QSlider::sliderReleased, this, [this] { cancelPreview(); });
        }
        readAppearance(initial);
        refresh();
        if (!editableCount) {
            setEnabled(false);
            setToolTip(tr("Track is locked"));
        }
    }

    void cancelPreview() {
        if (!std::exchange(previewing, false)) return;
        if (restore) restore();
    }

    Apply commit;
    std::function<std::optional<LaneColorMetadata::Selection>()> inspect;
    std::function<void()> restore;
    const ColorPalette *paletteModel;
    std::weak_ptr<const int> paletteLifetime;
    quint64 paletteRevision = ~quint64(0);
    int targetCount = 0, editableCount = 0;
    bool hasPaint = false, hasTexture = false;
    QVector<ColorPreset> definitions;
    QVector<ColorPalette::Category> categories;
    int catalogSize = 0;
    Pill *colorPill, *texturePill;
    QString textureOverride;
    bool absoluteOpacity = false;
    int selectedSwatch = -1;
    QLabel *swatchName;
    QSlider *opacity, *textureScale;
    QLabel *percentage, *scalePercentage, *status;
    bool previewing = false;

    void readAppearance(const LaneColorMetadata::Selection &state) {
        if (!paletteLifetime.expired() && paletteRevision != paletteModel->revision()) {
            definitions = paletteModel->state().presets;
            definitions += LaneColor::resolveSwatches();
            categories = paletteModel->state().categories;
            catalogSize = definitions.size();
            paletteRevision = paletteModel->revision();
        }
        definitions.resize(catalogSize);
        const auto &current = state.color;
        selectedSwatch = current ? definitions.indexOf(current->swatch) : -1;
        if (current && selectedSwatch < 0) {
            selectedSwatch = definitions.size();
            definitions.append(current->swatch);
        }
        if (state.mixed) selectedSwatch = -2;
        textureOverride = current ? current->textureOverride : QString{};
        absoluteOpacity = current && current->absoluteOpacity;
        const QSignalBlocker blockOpacity(opacity), blockScale(textureScale);
        opacity->setValue(current ? current->opacity : LaneColor::defaultOpacity);
        textureScale->setValue(current ? current->textureScale : LaneColor::defaultTextureScale);
    }

    std::optional<LaneColor> value() const {
        if (selectedSwatch < 0) return {};
        return LaneColor{definitions.at(selectedSwatch), opacity->sliderPosition(),
            textureOverride, textureScale->sliderPosition(), absoluteOpacity};
    }
    void addChoices(QMenu &menu, const std::function<void()> &openManager) {
        MenuOverflowScroll::enableNativeRows(menu);
        if (openManager) {
            auto manager = menu.addAction(tr("Color Manager…"));
            manager->setObjectName("openGateLaneColorManager");
            connect(manager, &QAction::triggered, this, openManager);
        }
        auto none = menu.addAction(tr("None"));
        none->setObjectName("openGateLaneColorNone");
        none->setCheckable(true);
        none->setChecked(selectedSwatch == -1);
        none->setEnabled(editableCount > 0);
        connect(none, &QAction::triggered, this, [this] { select(-1); });
        if (targetCount > editableCount)
            menu.addSection(tr("%n locked tracks", nullptr, targetCount - editableCount));
        if (definitions.isEmpty()) return;
        if (targetCount > 1)
            menu.addSection(tr("%n selected tracks", nullptr, targetCount));
        else
            menu.addSeparator();
        const auto addSwatch = [&](int index) {
            const auto &definition = definitions.at(index);
            auto swatch = menu.addAction(definition.name);
            swatch->setProperty("openGateLaneSwatchId", definition.id);
            swatch->setCheckable(true);
            swatch->setChecked(selectedSwatch >= 0 && definitions.at(selectedSwatch).id == definition.id);
            swatch->setEnabled(editableCount > 0);
            new MenuActionColorSwatch(&menu, swatch, definition);
            connect(swatch, &QAction::triggered, this, [this, index] { select(index); });
        };
        QSet<int> grouped;
        const bool hasOrphan = definitions.size() > catalogSize &&
            std::none_of(definitions.cbegin(), definitions.cbegin() + catalogSize, [&](const ColorPreset &entry) {
                return entry.id == definitions.last().id;
            });
        const int choices = catalogSize + (hasOrphan ? 1 : 0);
        menu.addSection(tr("Resolve Swatches"));
        for (int index = 0; index < choices; ++index) {
            if (definitions.at(index).category != LaneColor::resolveCategory) continue;
            addSwatch(index);
            grouped.insert(index);
        }
        ColorPresetMenu::addCategoryRows(categories, definitions, choices,
            [&](const QString &name) { menu.addSection(name); }, [&](int index) {
                addSwatch(index);
                grouped.insert(index);
            });
        for (int index = 0; index < choices; ++index)
            if (!grouped.contains(index)) addSwatch(index);
    }

    void openTexturePicker() {
        if (!texturePill->isEnabled()) return;
        auto picker = new QMenu(texturePill);
        picker->setObjectName("openGateLaneTexturePicker");
        connect(picker, &QMenu::aboutToHide, picker, &QObject::deleteLater);
        const auto swatch = selectedSwatch >= 0 ? definitions.at(selectedSwatch) : ColorPreset{};
        const auto addTexture = [&](const QString &label, const QString &id) {
            auto choice = picker->addAction(label);
            choice->setProperty("openGateLaneTextureId", id);
            choice->setCheckable(true);
            choice->setChecked(selectedSwatch >= 0 && id == textureOverride);
            ColorPreset sample;
            sample.color = palette().color(QPalette::Mid);
            sample.texture = id.isEmpty() ? swatch.texture : id;
            sample.strength = swatch.strength;
            new MenuActionColorSwatch(picker, choice, sample);
            connect(choice, &QAction::triggered, this, [this, id] {
                textureOverride = id;
                if (selectedSwatch == -2) hasTexture = id != "flat";
                save([id](std::optional<LaneColor> lane) {
                    if (lane) lane->textureOverride = id;
                    return lane;
                });
            });
        };
        addTexture(tr("From swatch"), {});
        const auto ids = ColorPreset::textures();
        const auto labels = ColorPreset::textureNames();
        for (int i = 0; i < ids.size(); ++i)
            addTexture(labels.at(i), ids.at(i));
        picker->popup(texturePill->mapToGlobal(QPoint(0, texturePill->height())));
    }

    void select(int index) {
        if (index != selectedSwatch && index >= 0) {
            const auto lane = LaneColor::fromSwatch(definitions.at(index));
            const QSignalBlocker blockOpacity(opacity), blockScale(textureScale);
            opacity->setValue(lane.opacity);
            textureScale->setValue(lane.textureScale);
            textureOverride = lane.textureOverride;
            absoluteOpacity = lane.absoluteOpacity;
        }
        selectedSwatch = index;
        const auto assignment = value();
        hasPaint = assignment.has_value();
        hasTexture = assignment && assignment->appearance().texture != "flat";
        save([assignment](auto) { return assignment; });
    }
    static LaneColorMetadata::Edit sliderEdit(bool opacity, int value) {
        return [opacity, value](std::optional<LaneColor> lane) {
            if (lane) {
                if (opacity) lane->opacity = value;
                else lane->textureScale = value;
            }
            return lane;
        };
    }
    void save(const LaneColorMetadata::Edit &edit) {
        previewing = false;
        refresh();
        status->setText(tr("Couldn’t save lane color"));
        status->setVisible(!commit || !commit(edit));
    }
    std::optional<LaneColor> refresh() {
        const auto selection = value();
        const auto definition = selection && !paletteLifetime.expired()
            ? paletteModel->find(selection->swatch.id) : nullptr;
        swatchName->setText(definition ? definition->name : selection ? selection->swatch.name :
                            selectedSwatch == -2 ? tr("Mixed") : tr("None"));
        colorPill->setToolTip(swatchName->text());
        colorPill->setLane(selection);
        texturePill->setLane(selection);
        opacity->setEnabled(bool(selection) || (targetCount > 1 && hasPaint));
        texturePill->setEnabled(opacity->isEnabled());
        const auto textureIndex = ColorPreset::textures().indexOf(textureOverride);
        texturePill->setToolTip(textureIndex < 0 ? tr("From swatch")
            : ColorPreset::textureNames().at(textureIndex));
        textureScale->setEnabled(selection ? selection->appearance().texture != "flat"
                                           : targetCount > 1 && hasTexture);
        percentage->setText(QString::number(opacity->sliderPosition()) + "%");
        scalePercentage->setText(QString::number(textureScale->sliderPosition()) + "%");
        return selection;
    }
};
} // namespace Unbound
