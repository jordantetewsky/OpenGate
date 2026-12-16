// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/colormanagerwidget.h"
namespace OpenGateTest {
template <class Check> void stockPaletteChecks(Check check, const QString &directory) {
    Unbound::ColorPalette palette(directory + "/protected-colors.json");
    Unbound::ColorPaletteDrafts drafts(nullptr, directory + "/protected-colors.drafts");
    QStringList names;
    for (const auto &preset : palette.state().presets)
        names.append(preset.name);
    check(names == QStringList({"Red", "Honey", "Sea Blue", "Dark purple", "Bubble Gum", "Willow Forest",
                               "Pastel Gradient", "Funhouse", "RAINBOW", "Blue Marble Cake"}),
          "a fresh profile gets the ten shipped colors in display order");
    const auto willow = palette.state().presets.value(5);
    const auto marble = palette.state().presets.value(9);
    check(willow.texture == "brushed-coarse" && willow.textureScale == 25 &&
              marble.texture == "grain-medium" && marble.stops.size() == 3,
          "the seed preserves distinct saved texture scales and gradient stops");
    Unbound::ColorPalette existing(directory + "/existing-profile.json");
    auto privatePalette = existing.state();
    privatePalette.presets = {willow};
    privatePalette.presets[0].name = "My Willow";
    check(existing.replace(privatePalette).isEmpty(), "existing profile fixture is saved");
    Unbound::ColorPalette reopened(existing.location());
    check(Unbound::ColorPalette::encode(reopened.state()) == Unbound::ColorPalette::encode(privatePalette),
          "reopening a customized profile preserves edits and deliberately removed starter colors");
    auto custom = palette.state().presets.value(0);
    custom.id = "custom-comparison";
    custom.name = "My blue";
    custom.color = QColor("#2057b4");
    check(palette.update(custom).isEmpty(),
          "custom swatches remain editable alongside protected native colors");
    const auto original = Unbound::ColorPalette::encode(palette.state());
    const auto revision = palette.revision();
    QObject observer;
    int changes = 0;
    palette.subscribe(&observer, [&] { ++changes; });
    auto reserved = custom;
    reserved.id = "native-blue";
    check(!palette.update(reserved).isEmpty() &&
              Unbound::ColorPalette::encode(palette.state()) == original &&
              palette.revision() == revision && changes == 0,
          "reserved native swatch IDs cannot be inserted or overridden by custom updates");
    auto injected = palette.state();
    injected.categories.append(Unbound::ColorPalette::Category{"stock", "Renamed Resolve colors"});
    check(!palette.import(Unbound::ColorPalette::encode(injected)).isEmpty() &&
              Unbound::ColorPalette::encode(palette.state()) == original,
          "custom import cannot replace the protected native category");
    Unbound::ColorManagerWidget manager(palette, drafts);
    auto stock = manager.findChild<QLabel *>("openGateStockColorComparison");
    auto editor = dynamic_cast<Unbound::ColorPresetEditor *>(
        manager.findChild<QWidget *>("openGateColorPresetEditor"));
    if (!editor)
        for (auto candidate : manager.findChildren<QWidget *>())
            if ((editor = dynamic_cast<Unbound::ColorPresetEditor *>(candidate)))
                break;
    auto tree = manager.findChild<QTreeWidget *>("openGatePaletteCategories");
    check(stock && editor && tree, "the manager displays the automatic Resolve match");
    if (!stock || !editor || !tree) return;
    check(stock->text() == Unbound::ClipColorFallback::nearest(editor->value()),
          "the displayed match uses the same calculation as clip assignment");
    for (auto item : tree->findItems(custom.name, Qt::MatchExactly | Qt::MatchRecursive))
        tree->setCurrentItem(item);
    check(editor->value().id == custom.id && stock->text() == Unbound::ClipColorFallback::nearest(custom),
          "selecting a saved swatch updates the editor and stock match together");
    auto edited = editor->value();
    edited.stops = {{"start", QColor("#EB6E01"), 0, 1}, {"end", QColor("#FFA833"), 1, 1}};
    const QString beforeEdit = stock->text();
    editor->restoreDraft(custom, edited);
    check(stock->text() != beforeEdit && stock->text() == Unbound::ClipColorFallback::nearest(edited) &&
              Unbound::ColorPalette::encode(palette.state()) == original,
          "an unsaved gradient updates the match without writing the saved preset");
    QPushButton *remove = nullptr;
    for (auto button : manager.findChildren<QPushButton *>())
        if (button->text() == "Remove Color")
            remove = button;
    if (remove)
        remove->click();
    check(remove && !palette.find(custom.id) && palette.state().presets.size() == names.size() &&
              stock->text() == Unbound::ClipColorFallback::nearest(editor->value()),
          "removing a custom preset switches the displayed match to the remaining swatch");
}
} // namespace OpenGateTest
