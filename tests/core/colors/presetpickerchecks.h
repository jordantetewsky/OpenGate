// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/colormanagerwidget.h"
#include <QContextMenuEvent>

namespace OpenGateTest {
template <class Check>
void presetPickerChecks(Check check, Unbound::ColorManagerWidget &manager,
                        Unbound::ColorPresetEditor &editor, Unbound::ColorPalette &palette) {
    const auto settle = [] {
        for (int i = 0; i < 8; ++i)
            QApplication::processEvents();
    };
    auto pick = dynamic_cast<Unbound::ColorPickerButton *>(
        editor.findChild<QWidget *>("openGateColorPickerButton"));
    auto sample = manager.findChild<QWidget *>("openGateColorPresetPreview");
    check(pick && sample, "assembled editor exposes a clickable color pill and its sample preview");
    if (!pick || !sample)
        return;
    const auto original = editor.value();
    const auto before = sample->grab().toImage();
    pick->click();
    settle();
    QPointer<QWidget> popup = pick->findChild<QWidget *>("openGateColorPickerPopup");
    auto plane = popup ? popup->findChild<QWidget *>("openGateColorPickerPlane") : nullptr;
    check(popup && popup->isVisible() && plane,
          "clicking the color pill opens its compact picker beside the editor");
    if (!popup || !plane)
        return;
    const QPointF at(plane->width() * .25, plane->height() * .35);
    QMouseEvent drag(QEvent::MouseButtonPress, at, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(plane, &drag);
    settle();
    check(editor.modified() && editor.value().color != original.color &&
              *palette.find(original.id) == original && sample->grab().toImage() != before,
          "picker drag repaints the real sample immediately without committing the palette");
    auto cancel = popup->findChild<QPushButton *>("openGatePickerCancel");
    check(cancel != nullptr, "live picker offers Cancel");
    if (cancel)
        cancel->click();
    settle();
    check(editor.value() == original && !editor.modified() && sample->grab().toImage() == before,
          "Cancel restores the exact draft color and sample without changing saved paint");
    auto gradient = original;
    gradient.stops = {{"left", Qt::red, 0, 1}, {"right", Qt::blue, 1, 1}};
    gradient.color = Qt::red;
    check(palette.update(gradient).isEmpty(), "gradient fixture uses the existing palette owner");
    editor.setPreset(gradient);
    auto bar = editor.findChild<Unbound::ColorGradientStopBar *>("openGateGradientStopBar");
    check(bar, "gradient editor exposes its stop handles");
    if (!bar)
        return;
    QMouseEvent openStop(QEvent::MouseButtonDblClick, QPointF(bar->width() - 12, 45),
                         Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(bar, &openStop);
    settle();
    popup = pick->findChild<QWidget *>("openGateColorPickerPopup");
    // Retired popups are deleted at the normal deferred-delete event boundary.
    for (auto candidate : pick->findChildren<QWidget *>("openGateColorPickerPopup"))
        if (candidate->isVisible())
            popup = candidate;
    auto hex = popup ? popup->findChild<QLineEdit *>("openGatePickerHex") : nullptr;
    check(hex && pick->accessibleName().startsWith("Gradient stop 2 of 2"),
          "gradient picker identifies the selected stop rather than editing the whole gradient");
    if (!hex)
        return;
    hex->selectAll();
    QKeyEvent typed(QEvent::KeyPress, 0, Qt::NoModifier, "#7138AF");
    QApplication::sendEvent(hex, &typed);
    settle();
    check(editor.value().stops[0].color == gradient.stops[0].color &&
              editor.value().stops[1].color == QColor("#7138af") &&
              *palette.find(gradient.id) == gradient,
          "live picker edits only the selected gradient stop and leaves saved settings intact");
    if (const auto snapshot = qEnvironmentVariable("OPENGATE_COLOR_PICKER_SNAPSHOT");
        !snapshot.isEmpty())
        check(popup->grab().save(snapshot), "compact picker screenshot writes successfully");
    auto done = popup->findChild<QPushButton *>("openGatePickerDone");
    check(done != nullptr, "live picker offers Done");
    if (done)
        done->click();
    settle();
    check(editor.modified() && *palette.find(gradient.id) == gradient,
          "Done retains the preview draft and does not silently save the preset");
    editor.findChild<QPushButton *>("openGateUpdatePreset")->click();
    check(!editor.modified() && palette.find(gradient.id)->stops[1].color == QColor("#7138af"),
          "Update Preset commits the selected-stop edit through the existing palette owner");
    const auto saved = editor.value();
    pick->click();
    settle();
    for (auto candidate : pick->findChildren<QWidget *>("openGateColorPickerPopup"))
        if (candidate->isVisible())
            popup = candidate;
    hex = popup->findChild<QLineEdit *>("openGatePickerHex");
    hex->selectAll();
    QKeyEvent nextColor(QEvent::KeyPress, 0, Qt::NoModifier, "#22AA44");
    QApplication::sendEvent(hex, &nextColor);
    QKeyEvent escape(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    QApplication::sendEvent(hex, &escape);
    settle();
    check(editor.value() == saved && (!popup || !popup->isVisible()),
          "Escape from the picker text field cancels that pick without reverting other edits");
    auto data = palette.state();
    data.categories.append(Unbound::ColorPalette::Category{"target", "Target category"});
    auto anchor = saved;
    anchor.id = "insertion-anchor";
    anchor.category = "target";
    auto next = anchor;
    next.id = "insertion-next";
    data.presets.append(anchor);
    data.presets.append(next);
    check(palette.replace(data).isEmpty(), "prepare a category and adjacent swatches");
    auto category = manager.findChild<QTreeWidget *>("openGatePaletteCategories");
    auto categoryEditor = category ? dynamic_cast<Unbound::ColorCategoryEditor *>(category->parentWidget()) : nullptr;
    check(categoryEditor, "manager exposes its category editor");
    if (!categoryEditor) return;
    categoryEditor->setData(palette.state(), next.id);
    category->setCurrentItem(category->currentItem()->parent()->child(0));
    auto add = manager.findChild<QPushButton *>("openGateAddColor");
    check(add, "Color Manager exposes Add Color");
    if (!add) return;
    add->click();
    settle();
    const auto created = editor.value();
    const auto &presets = palette.state().presets;
    check(created.category == "target" && palette.find(created.id) &&
              presets.size() >= 3 && presets[presets.size()-2].id == created.id &&
              presets[presets.size()-3].id == anchor.id && presets.back().id == next.id,
          "one Add Color click saves and selects the swatch directly after the selected swatch");
    const auto name = editor.findChild<QLineEdit *>("openGatePresetName");
    check(name && name->selectedText() == created.name,
          "the saved swatch's name is selected for immediate editing");
    for (auto candidate : pick->findChildren<QWidget *>("openGateColorPickerPopup"))
        check(!candidate->isVisible(), "adding a swatch requires no picker confirmation");

    const auto rename = [&](QTreeWidgetItem *item, const QString &label, const QString &name) {
        const QPoint point = category->visualItemRect(item).center();
        QContextMenuEvent context(QContextMenuEvent::Mouse, point,
                                  category->viewport()->mapToGlobal(point));
        QApplication::sendEvent(category->viewport(), &context);
        QMenu *menu = nullptr;
        for (auto candidate : category->findChildren<QMenu *>("openGatePaletteRowMenu"))
            if (candidate->isVisible()) menu = candidate;
        const auto actions = menu ? menu->actions() : QList<QAction *>{};
        const auto action = std::find_if(actions.cbegin(), actions.cend(),
            [&](const QAction *candidate) { return candidate->text() == label; });
        check(action != actions.cend(), "the context menu offers actions for the hovered row type");
        if (action == actions.cend()) return;
        QTimer answer;
        answer.setInterval(5);
        QObject::connect(&answer, &QTimer::timeout, [&] {
            for (auto widget : QApplication::topLevelWidgets())
                if (auto dialog = qobject_cast<QInputDialog *>(widget)) {
                    dialog->setTextValue(name);
                    dialog->accept();
                }
        });
        answer.start();
        (*action)->trigger();
        menu->close();
        settle();
    };
    category->scrollToItem(category->currentItem()->parent());
    rename(category->currentItem()->parent(), "Rename Category…", "Renamed category");
    check(palette.state().categories.back().name == "Renamed category" &&
              editor.value().id == created.id,
          "right-click renames the category without replacing the selected swatch");
    category->scrollToItem(category->currentItem()->parent()->child(0));
    rename(category->currentItem()->parent()->child(0), "Rename Color…", "Renamed swatch");
    check(palette.find(anchor.id)->name == "Renamed swatch" && editor.value().id == created.id,
          "right-click renames the targeted swatch rather than the current selection");
    rename(category->currentItem()->parent(), "New Category…", "Created through menu");
    check(palette.state().categories.back().name == "Created through menu",
          "right-click creates a category");
    auto targetCategory = category->topLevelItem(category->topLevelItemCount() - 1);
    category->scrollToItem(targetCategory);
    rename(targetCategory, "New Color", {});
    check(editor.value().id != created.id && palette.find(editor.value().id) &&
              editor.value().category == palette.state().categories.back().id,
          "right-click creates a saved swatch in the hovered category");
}
} // namespace OpenGateTest
