// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkerprojection.h"
#include <QPointer>

namespace Unbound {
// Capture the document before dispatch. A new ruler marker can exist in
// Resolve's sequence before its graphics item or the playhead is painted.
class NativeEditMarkerPlacement {
public:
    explicit NativeEditMarkerPlacement(QGraphicsView *view,const QString &timeline)
        :view(view),scene(view->scene()),timeline(timeline),frame(NativeEditTiming::playhead(view)) {
        const auto selected=TimelineClipSelection::selected(view);
        if(selected.isEmpty() && frame && NativeEditTiming::sequenceId(view)==QUuid(timeline))
            before=NativeEditMarkerText(NativeEditTiming::sequence(view)).rulerFrames();
        if(!before)visible=NativeEditMarkerProjection(view).collect(timeline).markerKeys();
    }
    bool current() const {
        return view && scene && view->scene()==scene && NativeEditMarkerProjection(view).surface()->isVisible() &&
               MacNativeMarkerIdentity::timeline()==timeline && currentWorkspacePage(resolveMainWindow())=="edit" &&
               (!frame || NativeEditTiming::playhead(view)==frame);
    }
    static bool createdAt(const QSet<qint64> &before,const QSet<qint64> &after,qint64 frame) {
        return !before.contains(frame) && after.contains(frame) && after.size()==before.size()+1 &&
               (before-after).isEmpty();
    }
    std::optional<MarkerAnchor> added(const QString &color) const {
        if(!before)return NativeEditMarkerProjection(view).collect(timeline).addedMarker(visible,color);
        const NativeEditMarkerText source(NativeEditTiming::sequence(view));
        const auto after=source.rulerFrames();
        if(!after || !createdAt(*before,*after,*frame))return {};
        const auto marker=source.atFrame(*frame);
        if(!marker || (!marker->color.isEmpty() && marker->color!=color))return {};
        return MarkerAnchor{timeline,{},*frame};
    }
private:
    QPointer<QGraphicsView> view;
    QPointer<QGraphicsScene> scene;
    QString timeline;
    std::optional<qint64> frame;
    std::optional<QSet<qint64>> before;
    QSet<QString> visible;
};
}
