// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolormenu.h"

namespace Unbound {
// Bind a verified native track context to its metadata and the view's paint
// presentation. A page adapter supplies identity, selection and a paint sink.
class TimelineLaneCommands {
  public:
    using Present = std::function<void(const LaneColorMetadata::Assignments &)>;
    struct Context {
        LaneTrackSelection selection;
        // A production replacement must submit one native history event for
        // the entire before/after manifest and refresh this view on Undo/Redo.
        LaneColorMetadata metadata;
        std::function<bool()> timelineIsCurrent;
        Present present;
        QString headerTrack = {};
        std::function<bool(const QString &)> editable = {};
        std::function<void()> clearSelection = {};
        bool allowMenuWithoutTrackColor = false;
    };
    using ResolveContext = std::function<std::optional<Context>(QWidget &, QPoint)>;

    static void prepare(QMenu &parent, QAction &nativeTrackColor, const ColorPalette &palette,
                        Context context, std::function<void()> openManager = {}) {
        prepare(parent, &nativeTrackColor, palette, std::move(context), std::move(openManager));
    }

    static bool prepare(QMenu &parent, QAction *nativeTrackColor, const ColorPalette &palette,
                        Context context, std::function<void()> openManager = {}) {
        if ((!nativeTrackColor && !context.allowMenuWithoutTrackColor) || !current(context)) return false;
        return LaneColorMenu::insertAfter(parent, nativeTrackColor, palette, context.selection,
            context.metadata, hooks(context, std::move(openManager))) != nullptr;
    }

    static LaneColorMenu *headerControls(QWidget &parent, const ColorPalette &palette,
                                        const Context &context, std::function<void()> openManager = {}) {
        if (!current(context)) return nullptr;
        return LaneColorMenu::createControls(parent, palette, context.selection,
            context.metadata, hooks(context, std::move(openManager)), context.headerTrack);
    }

    static void refresh(const Context &context) { project(context, {}, nullptr); }

  private:
    static LaneColorMenu::Hooks hooks(const Context &context, std::function<void()> openManager) {
        const auto selected = context.selection.keys();
        return {
            [context] { return current(context); },
            [context] { refresh(context); },
            [context, selected](const LaneColorMetadata::Edit &edit) {
                if (context.editable && !context.headerTrack.isEmpty() &&
                    !context.editable(context.headerTrack)) return;
                QStringList editable;
                for (const auto &key : selected)
                    if (!context.editable || context.editable(key)) editable.append(key);
                project(context, editable, &edit);
            },
            std::move(openManager), context.editable,
            context.clearSelection ? std::function<void()>{[context] {
                if (current(context)) context.clearSelection();
            }} : std::function<void()>{}};
    }

    static void project(const Context &context, const QStringList &selected, const LaneColorMetadata::Edit *preview) {
        if (!context.present || !current(context)) return;
        auto saved = context.metadata.snapshot();
        if (!current(context)) return;
        if (saved && preview) {
            for (const auto &key : selected) {
                const auto it = saved->constFind(key);
                const auto paint = (*preview)(it != saved->cend() ? std::optional<LaneColor>{it.value()}
                                                                : std::nullopt);
                if (paint) saved->insert(key, *paint);
                else saved->remove(key);
            }
        }
        if (current(context)) context.present(saved.value_or(LaneColorMetadata::Assignments{}));
    }

    static bool current(const Context &context) {
        return context.timelineIsCurrent && context.timelineIsCurrent();
    }
};
} // namespace Unbound
