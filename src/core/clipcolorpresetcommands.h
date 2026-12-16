// SPDX-License-Identifier: MIT
#pragma once
#include "colorpresetmenu.h"
#include "menutrackingcommand.h"
#include "panelcommands.h"
#include "timelineclipcolorpreview.h"
#include <QScopedValueRollback>
namespace Unbound {
// Route committed palette IDs through the existing scoped command registry to
// the supplied Timeline selection adapter. No paint implementation or storage.
class ClipColorPresetCommands : public QObject {
  public:
    using Resolve = std::function<TimelineClipColorPreview *(QWidget *)>;
    ClipColorPresetCommands(QObject *owner, PanelCommands *commands, ColorPalette &palette,
                            Resolve resolve)
        : QObject(owner), commands(commands), palette(palette), resolve(std::move(resolve)),
          menu(this) {
        palette.subscribe(this, [this] { sync(); });
        sync();
    }
    ~ClipColorPresetCommands() override {
        if (commands)
            for (const auto &id : registered)
                commands->remove(commandId(id));
    }
    static QString selectedDocumentPreset(const ClipColorAssignmentBackend::Selection &selection) {
        QString id;
        for (const auto &value : selection.records) {
            if (!value.available || !value.present) return {};
            const auto record = ClipColorAssignment::decode(value.bytes);
            if (!record || !record->matchesNative(value.nativeColor) ||
                (!id.isEmpty() && id != record->paint.id)) return {};
            id = record->paint.id;
        }
        return id;
    }
    void prepare(QMenu *native, QWidget *origin,
                 const ClipColorAssignmentBackend::Selection *document = nullptr) {
        if (document) {
            const bool writable = !document->records.isEmpty() &&
                std::all_of(document->records.cbegin(), document->records.cend(),
                    [](const auto &record) { return record.available || record.needsNativeRecord; });
            menu.prepare(native, palette, selectedDocumentPreset(*document),
                [writable](const ColorPreset &preset) { return writable && preset.opaque(); },
                [this, apply = document->apply](const QString &id) {
                    const auto preset = palette.find(id);
                    if (!preset || !preset->opaque() || !apply) return;
                    const auto fallback = ClipColorFallback::nearest(*preset);
                    const ClipColorAssignment assignment{*preset, fallback};
                    MenuTrackingCommand::queue(this, [apply, assignment] {
                        apply(assignment.encode(), assignment.fallback, "Set Clip Color: " + assignment.paint.name);
                    });
                }, true);
            return;
        }
        auto target = resolve ? resolve(origin) : nullptr;
        if (!target) {
            menu.hide(native);
            return;
        }
        const bool selection = !textEditor(origin) && target->hasSelection();
        menu.prepare(
            native, palette, target->selectedPresetId(),
            [selection](const ColorPreset &p) { return selection && p.opaque(); },
            [this, origin = QPointer<QWidget>(origin)](QString id) {
                MenuTrackingCommand::queue(this, [this, origin, id] {
                    if (!origin || !commands)
                        return;
                    QScopedValueRollback<QPointer<QWidget>> guard(explicitFocus, origin);
                    commands->invoke(commandId(id), "opengate-command-menu");
                });
            }, target->persistent());
    }

  private:
    QPointer<PanelCommands> commands;
    ColorPalette &palette;
    Resolve resolve;
    ColorPresetMenu menu;
    QPointer<QWidget> explicitFocus;
    QSet<QString> registered;
    static QString commandId(const QString &id) {
        return "clip-color.timeline.preset." + id;
    }
    TimelineClipColorPreview *target() const {
        auto focus = explicitFocus ? explicitFocus.data() : QApplication::focusWidget();
        return focus && !textEditor(focus) && resolve ? resolve(focus) : nullptr;
    }
    void sync() {
        if (!commands)
            return;
        QSet<QString> next;
        QPointer<ClipColorPresetCommands> alive = this;
        for (const auto &preset : palette.state().presets) {
            const auto id = preset.id;
            next.insert(id);
            commands->replace({commandId(id), "Timeline Clip Color / " + preset.name,
                               [alive, id] {
                                   if (!alive)
                                       return false;
                                   const auto preset = alive->palette.find(id);
                                   const auto target = alive->target();
                                   return preset && preset->opaque() && target &&
                                          target->hasSelection();
                               },
                               [alive, id] {
                                   if (!alive)
                                       return;
                                   const auto preset = alive->palette.find(id);
                                   const auto target = alive->target();
                                   if (preset && target)
                                       target->applySelected(*preset);
                               },
                               "frameConformTimelines"});
        }
        for (const auto &id : registered)
            if (!next.contains(id))
                commands->remove(commandId(id));
        registered = std::move(next);
    }
};
} // namespace Unbound
