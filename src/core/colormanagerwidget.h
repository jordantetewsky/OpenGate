// SPDX-License-Identifier: MIT
#pragma once
#include "colorcategoryeditor.h"
#include "colordisplaysettings.h"
#include "colormanagerfiles.h"
#include "colorpalettedrafts.h"
#include "colorpalettetransfer.h"
#include "colorpreseteditor.h"
#include "colorpresetpreview.h"
#include "colorstockcomparison.h"
#include "markerlinemenu.h"
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QSplitter>
namespace Unbound {
// Compose the palette, category editor, one-preset draft editor and neutral
// preview. Hosting/docking, native clip assignment and history live elsewhere.
class ColorManagerWidget : public QWidget {
  public:
    ColorManagerWidget(ColorPalette &sharedPalette, ColorPaletteDrafts &recoveredDrafts,
                       QWidget *owner = nullptr)
        : QWidget(owner), palette(sharedPalette), drafts(recoveredDrafts) {
        setObjectName("openGateColorManagerPanel");
        setWindowTitle("Clips & Tracks Color Manager");
        resize(1000, 780);
        auto box = new QVBoxLayout(this);
        box->setContentsMargins(8, 8, 8, 8);
        box->setSpacing(8);
        tools = new QGridLayout;
        auto import = new QPushButton("Import Presets…"),
             exportButton = new QPushButton("Export Presets…"),
             thumbnail = new QPushButton("Preview Thumbnail…");
        textureToggle = new QCheckBox("Textures");
        textureToggle->setObjectName("openGateColorTexturesEnabled");
        display = ColorDisplaySettings::shared();
        textureToggle->setChecked(!display || display->texturesEnabled());
        tools->addWidget(import, 0, 0);
        tools->addWidget(exportButton, 0, 1);
        tools->addWidget(thumbnail, 1, 0);
        tools->addWidget(textureToggle, 1, 1);
        headerActions = {import, exportButton, thumbnail, textureToggle};
        if(display) {
            auto *wheels=new QPushButton("Wheel Placement");
            auto *menu=new QMenu(wheels);
            connect(menu,&QMenu::aboutToShow,this,[this,menu]{
                menu->clear();
                if(display)MarkerLineMenu::wheels(*menu,*display);
            });
            wheels->setMenu(menu);
            tools->addWidget(wheels,2,0);
            headerActions.append(wheels);
        }
        box->addLayout(tools);
        splitter = new QSplitter;
        box->addWidget(splitter, 1);
        categories = new ColorCategoryEditor;
        splitter->addWidget(categories);
        auto right = new QWidget;
        auto layout = new QVBoxLayout(right);
        layout->setContentsMargins(4, 4, 4, 4);
        layout->setSpacing(8);
        sample = new ColorPresetPreview;
        sample->setTextures(textureToggle->isChecked());
        layout->addWidget(sample);
        comparison = new ColorStockComparison;
        layout->addWidget(comparison);
        editor = new ColorPresetEditor;
        layout->addWidget(editor, 1);
        splitter->addWidget(right);
        splitter->setStretchFactor(1, 1);
        splitter->setSizes({250, 750});
        auto actions = new QHBoxLayout;
        auto add = new QPushButton("Add Color"), duplicate = new QPushButton("Duplicate"),
             remove = new QPushButton("Remove Color");
        add->setObjectName("openGateAddColor");
        actions->addWidget(add);
        actions->addWidget(duplicate);
        actions->addWidget(remove);
        actions->addStretch();
        layout->addLayout(actions);
        status = new QLabel;
        status->setWordWrap(true);
        status->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
        status->hide();
        box->addWidget(status);
        editor->preview = [this](const ColorPreset &p) {
            sample->setPreset(p);
            const auto reference = comparison->setPreset(p);
            sample->setReference(reference.first, reference.second);
            if (const auto saved = palette.find(p.id))
                drafts.record(p, *saved);
        };
        editor->commit = [this](const ColorPreset &p) {
            const auto error = palette.update(p);
            if (!report(error))
                return;
            drafts.discard(p.id);
            categories->setData(palette.state(), p.id);
            editor->setPreset(p);
        };
        categories->selected = [this](const QString &id) { select(id); };
        categories->presetRenamed = [this](const QString &id, const QString &name) {
            const auto saved = palette.find(id);
            if (!saved) return;
            auto renamed = *saved;
            renamed.name = name;
            auto draft = drafts.get(*saved);
            if (!report(palette.update(renamed))) return;
            draft.name = name;
            drafts.record(draft, renamed);
            categories->setData(palette.state(), selected);
            if (id == selected) editor->restoreDraft(renamed, draft);
        };
        categories->changed = [this](const ColorPalette::Data &next) {
            report(palette.replace(next));
            categories->setData(palette.state(), selected);
        };
        categories->colorRequested = [this](const QString &category, const QString &anchor) {
            addColor(category, anchor);
        };
        connect(add, &QPushButton::clicked, this, [this] {
            addColor(categories->insertionCategory(), categories->insertionAnchor());
        });
        connect(duplicate, &QPushButton::clicked, this, [this] {
            auto p = editor->value();
            p.id = ColorPalette::newId();
            p.name = (p.name + " copy").left(80);
            for (auto &s : p.stops)
                s.id = ColorPalette::newId();
            create(p);
        });
        connect(remove, &QPushButton::clicked, this, [this] {
            auto next = palette.state();
            for (int i = 0; i < next.presets.size(); ++i)
                if (next.presets[i].id == selected) {
                    next.presets.removeAt(i);
                    break;
                }
            if (report(palette.replace(next))) {
                drafts.discard(selected);
                selected.clear();
                reload();
            }
        });
        if (display)
            display->subscribe(this, [this](bool enabled) {
                const QSignalBlocker blocked(textureToggle);
                textureToggle->setChecked(enabled);
                sample->setTextures(enabled);
            });
        connect(textureToggle, &QCheckBox::toggled, this, [this](bool enabled) {
            if (!display)
                return;
            const auto error = display->setTexturesEnabled(enabled);
            if (!report(error)) {
                const QSignalBlocker blocked(textureToggle);
                textureToggle->setChecked(display->texturesEnabled());
            }
        });
        connect(thumbnail, &QPushButton::clicked, this, [this] {
            const auto file = QFileDialog::getOpenFileName(this, "Preview thumbnail", {},
                                                           "Images (*.png *.jpg *.jpeg *.webp)");
            if (file.isEmpty())
                return;
            QImage image;
            if (report(ColorManagerFiles::readThumbnail(file, image)))
                sample->setThumbnail(image);
        });
        connect(import, &QPushButton::clicked, this, [this] {
            const auto file = QFileDialog::getOpenFileName(this, "Import palette builder presets",
                                                           {}, "Palette JSON (*.json)");
            if (file.isEmpty())
                return;
            QByteArray bytes;
            if (!report(ColorManagerFiles::readPalette(file, bytes)))
                return;
            if (report(ColorPaletteTransfer::apply(bytes, palette, drafts))) {
                selected.clear();
                reload();
            }
        });
        connect(exportButton, &QPushButton::clicked, this, [this] {
            const auto file = QFileDialog::getSaveFileName(this, "Export saved presets",
                                                           "OpenGate Palette Presets.json",
                                                           "Palette JSON (*.json)");
            if (file.isEmpty())
                return;
            QByteArray bytes;
            if (report(ColorPaletteTransfer::encode(palette, drafts, bytes)))
                report(ColorManagerFiles::writePalette(file, bytes));
        });
        reload();
        if (!palette.error().isEmpty())
            report(palette.error());
        else if (!drafts.error().isEmpty())
            report(drafts.error());
        else if (display && !display->error().isEmpty())
            report(display->error());
    }
    ~ColorManagerWidget() override {
        editor->preview = {};
        editor->commit = {};
        categories->selected = {};
        categories->colorRequested = {};
        categories->presetRenamed = {};
        categories->changed = {};
    }

  protected:
    void resizeEvent(QResizeEvent *event) override {
        QWidget::resizeEvent(event);
        const bool stack = width() < 480;
        if (tools && stack != headerStacked) {
            headerStacked = stack;
            for (auto item : headerActions)
                tools->removeWidget(item);
            for (int i = 0; i < headerActions.size(); ++i)
                tools->addWidget(headerActions[i], stack ? i : i / 2, stack ? 0 : i % 2, 1,
                                 stack ? 2 : 1);
        }
        const auto orientation = width() < 720 ? Qt::Vertical : Qt::Horizontal;
        if (splitter && splitter->orientation() != orientation)
            splitter->setOrientation(orientation);
    }

  private:
    ColorPalette &palette;
    ColorCategoryEditor *categories;
    ColorPresetEditor *editor;
    ColorStockComparison *comparison;
    ColorPresetPreview *sample;
    QLabel *status;
    QCheckBox *textureToggle;
    QPointer<ColorDisplaySettings> display;
    QSplitter *splitter = nullptr;
    QGridLayout *tools = nullptr;
    QList<QWidget *> headerActions;
    bool headerStacked = false;
    QString selected;
    ColorPaletteDrafts &drafts;
    bool report(const QString &error) {
        status->setText(error);
        status->setVisible(!error.isEmpty());
        return error.isEmpty();
    }
    void select(QString id) {
        const auto saved = palette.find(id);
        if (!saved)
            return;
        auto draft = drafts.get(*saved);
        selected = id;
        editor->setEnabled(true);
        editor->restoreDraft(*saved, draft);
    }
    void reload() {
        categories->setData(palette.state(), selected);
        if (!palette.find(selected))
            selected =
                palette.state().presets.isEmpty() ? QString() : palette.state().presets.front().id;
        if (selected.isEmpty()) {
            editor->setEnabled(false);
            comparison->clear();
            return;
        }
        categories->setData(palette.state(), selected);
        select(selected);
    }
    void addColor(QString category, const QString &anchor) {
        ColorPreset p;
        p.id = ColorPalette::newId();
        p.name = "New Color";
        p.category = category.isEmpty() ? palette.state().categories.front().id : category;
        if (create(p, anchor))
            editor->focusName();
    }
    bool create(const ColorPreset &p, const QString &anchor = {}) {
        auto next = palette.state();
        const auto previous = std::find_if(next.presets.cbegin(), next.presets.cend(),
            [&](const auto &item) { return item.id == anchor && item.category == p.category; });
        if (previous == next.presets.cend())
            next.presets.append(p);
        else
            next.presets.insert(int(previous - next.presets.cbegin()) + 1, p);
        if (!report(palette.replace(next)))
            return false;
        selected = p.id;
        reload();
        return true;
    }
};
} // namespace Unbound
