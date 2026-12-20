// SPDX-License-Identifier: MIT
#pragma once
#include "timelineeditlanebackgroundprobe.h"

namespace Unbound {
// Reuse evidence from the same live section for its background fill when a
// newly exposed row has no matching sample yet. The painter still matches the
// exact recorded rectangle and color; row-specific gutter evidence stays local.
class TimelineEditLaneFillEvidence {
public:
    explicit TimelineEditLaneFillEvidence(QGraphicsView &view) : view(view) {}

    TimelineEditLaneFill::Fill match(QGraphicsObject &header, const QRectF &bounds,
                                    TimelineEditLaneFill::Surface surface,
                                    QGraphicsView *section, bool gutter = false, const QRectF &nativeBounds = {}) {
        using namespace TimelineEditLaneFill;
        const auto stored = TimelineEditLaneBackgroundProbe::evidence(view, header, surface == Surface::Header);
        const auto candidates = stored["opaque_fill_candidates"].toArray();
        if (gutter && !nativeBounds.isEmpty()) {
            const auto prior = rectangle(stored["native_strip"].toArray());
            const auto verified = last(prior, candidates, surface, true);
            // A measured, full-height gutter follows its own native row. Its
            // exact rectangle/color are checked again by LaneBackgroundReplay.
            if (!verified.rect.isEmpty() && prior.width() == nativeBounds.width() &&
                qAbs(verified.rect.top() - prior.top()) <= 1 &&
                qAbs(verified.rect.bottom() - prior.bottom()) <= 1) {
                const auto moved = verified.rect.adjusted(nativeBounds.left() - prior.left(),
                    nativeBounds.top() - prior.top(), nativeBounds.right() - prior.right(),
                    nativeBounds.bottom() - prior.bottom());
                if (moved.intersects(bounds)) return {moved, verified.color};
            }
        }
        const auto row = last(bounds, candidates, surface, gutter);
        if (!row.rect.isEmpty() || gutter || !section) return row;
        auto cached = sections.constFind(section);
        if (cached == sections.cend())
            cached = sections.insert(section, TimelineEditLaneBackgroundProbe::sectionCandidates(view, *section));
        return last(bounds, cached.value(), surface);
    }
private:
    static QRectF rectangle(const QJsonArray &array) {
        if (array.size() != 4) return {};
        return {array[0].toDouble(), array[1].toDouble(), array[2].toDouble(), array[3].toDouble()};
    }
    QGraphicsView &view;
    QHash<QGraphicsView *, QJsonArray> sections;
};
}
