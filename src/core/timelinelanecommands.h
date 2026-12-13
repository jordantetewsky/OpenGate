// SPDX-License-Identifier: MIT
#pragma once
#include "lanecolormenu.h"
#include "timelinelanepresentation.h"

namespace Unbound {
// Bind a verified native track context to its metadata and the view's paint
// presentation. A page adapter supplies identity, selection and paint bounds.
class TimelineLaneCommands {
  public:
    struct LaneBounds {
        QString key;
        QRectF background;
        QRectF bounds;
        QColor nativeColor;
    };
    struct Context {
        QPointer<QGraphicsView> view;
        QPointer<QGraphicsScene> scene;
        LaneTrackSelection selection;
        // A production replacement must submit one native history event for
        // the entire before/after manifest and refresh this view on Undo/Redo.
        LaneColorMetadata metadata;
        std::function<bool()> timelineIsCurrent;
        std::function<QVector<LaneBounds>()> visibleLanes;
        QString headerTrack = {};
        std::function<bool(const QString &)> editable = {};
        std::function<void()> clearSelection = {};
    };
    using ResolveContext = std::function<std::optional<Context>(QWidget &, QPoint)>;

    static void prepare(QMenu &parent, QAction &nativeTrackColor, const ColorPalette &palette,
                        Context context, std::function<void()> openManager = {}) {
        if (!current(context)) return;
        LaneColorMenu::insertAfter(parent, nativeTrackColor, palette, context.selection,
            context.metadata, hooks(context, std::move(openManager)));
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
        if (!current(context)) return;
        const auto assignments = context.metadata.snapshot();
        if (!current(context)) return;

        LaneBackgroundReplay::Underlays underlays;
        if (assignments && context.visibleLanes) {
            for (const auto &lane : context.visibleLanes()) {
                const auto saved = assignments->constFind(lane.key);
                auto paint = saved != assignments->cend() ? std::optional<LaneColor>{saved.value()}
                                                           : std::nullopt;
                if (preview && selected.contains(lane.key)) paint = (*preview)(std::move(paint));
                if (paint) underlays.append({lane.background, lane.bounds, lane.nativeColor, *paint});
            }
        }
        if (current(context))
            TimelineLanePresentation::ensure(context.view)->publish(context.scene, std::move(underlays));
    }

    static bool current(const Context &context) {
        return context.timelineIsCurrent && context.timelineIsCurrent() &&
            context.view && context.scene && context.view->scene() == context.scene;
    }
};
} // namespace Unbound
