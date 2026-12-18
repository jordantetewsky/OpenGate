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
                                    QGraphicsView *section, bool gutter = false) {
        using namespace TimelineEditLaneFill;
        const auto candidates = TimelineEditLaneBackgroundProbe::evidence(view, header,
            surface == Surface::Header)["opaque_fill_candidates"].toArray();
        const auto row = last(bounds, candidates, surface, gutter);
        if (!row.rect.isEmpty() || gutter || !section) return row;
        auto cached = sections.constFind(section);
        if (cached == sections.cend())
            cached = sections.insert(section, TimelineEditLaneBackgroundProbe::sectionCandidates(view, *section));
        return last(bounds, cached.value(), surface);
    }
private:
    QGraphicsView &view;
    QHash<QGraphicsView *, QJsonArray> sections;
};
}
