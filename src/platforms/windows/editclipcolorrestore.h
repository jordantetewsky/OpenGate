// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativetimelineclippaint.h"
#include "nativeclipcolorrecord.h"

namespace Unbound {
// Restore clip paint carried into Windows in a native project. The shared
// binding remains the owner of display damage and the rendering entry points.
class WindowsEditClipColorRestore final : public QObject {
  public:
    explicit WindowsEditClipColorRestore(QGraphicsView &view) : QObject(&view), view(&view) {
        setObjectName("openGateWindowsEditClipColorRestore");
        new TimelineClipColorRestore(&view, this, [this] { reload(); });
    }

  private:
    QPointer<QGraphicsView> view;
    QHash<QGraphicsObject *, ColorPreset> imported;

    void reload() {
        if (!view || !view->scene()) return;
        auto bindings = TimelineClipColorBindings::ensure(view);
        TimelineClipColorBindings::RepaintBatch batch(bindings);
        QHash<QGraphicsObject *, ColorPreset> current;
        QSet<QGraphicsObject *> seen;
        for (auto surface : TimelineClipSelection::views(view)) {
            if (!surface->scene()) continue;
            for (auto item : surface->scene()->items()) {
                const auto clip = TimelineClipSelection::container(item);
                if (!clip || seen.contains(clip)) continue;
                seen.insert(clip);
                const auto swatch = WindowsNativeClipColorRecord::swatch(clip);
                if (!swatch) continue;
                const auto old = imported.constFind(clip);
                if (old != imported.cend() && *old == *swatch && bindings->presetId(clip) == swatch->id)
                    current.insert(clip, *old);
                else if (bindings->apply(surface, clip, *swatch))
                    current.insert(clip, *swatch);
            }
        }
        QSet<QGraphicsObject *> removed;
        for (auto entry = imported.cbegin(); entry != imported.cend(); ++entry)
            if (!current.contains(entry.key()) && bindings->presetId(entry.key()) == entry->id)
                removed.insert(entry.key());
        if (!removed.isEmpty()) bindings->clear(removed);
        imported = std::move(current);
        if (!imported.isEmpty() && NativeTimelineClipPaint::usesOriginalViewport(view) &&
            !view->viewport()->findChild<QWidget *>("openGateNativeClipPaint", Qt::FindDirectChildrenOnly))
            new NativeTimelineClipPaint(view);
    }
};
} // namespace Unbound
