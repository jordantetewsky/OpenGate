// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadclipdragtarget.h"
#include <QScrollBar>

namespace Unbound {
// Keep the pointer in the captured track section. Beyond its visible edge,
// spend the remaining movement on the native scroll bar. The next drag
// event sees the new scene coordinates even if the pointer hasn't moved.
class TrackpadVerticalFollow {
public:
    void begin(const TrackpadClipDragTarget::Start &start) {
        track=start.track;
        clip=start.clip;
        const auto *host=dynamic_cast<TimelineContentViewport *>(start.surface->parentWidget());
        scale=host?host->contentScale():1.;
        auto *root=host?host->nativeView():qobject_cast<QGraphicsView *>(start.surface->parentWidget());
        if(!root || !track)return;
        const auto scene=TimelineClipSelection::rootBounds(root,track,
            track->viewportTransform().inverted().mapRect(QRectF(track->viewport()->rect())));
        auto bounds=host?host->projectGlyph(scene).boundingRect().intersected(host->visibleTracks()):
            root->viewportTransform().mapRect(scene).toAlignedRect().intersected(start.surface->rect());
        if(bounds.isEmpty())return;
        bounds.translate(start.surface->mapToGlobal({}));
        limits=bounds.adjusted(0,1,0,-1);
        const int inset=qMin(bounds.height()/4,qMax(2,start.rowHeight/2));
        scrollLimits=bounds.adjusted(0,inset,0,-inset);
    }
    bool apply(QPointF &point) {
        if(!track || limits.isEmpty())return false;
        auto *bar=track->verticalScrollBar();
        const auto top=bar->value()>bar->minimum()?scrollLimits.top():limits.top();
        const auto bottom=bar->value()<bar->maximum()?scrollLimits.bottom():limits.bottom();
        const auto y=qBound(double(top),point.y(),double(bottom));
        const auto overflow=point.y()-y;
        point.setY(y);
        if(!overflow)return false;
        const auto before=bar->value();
        const auto requested=before+qRound(overflow/scale);
        if(requested==before)return false;
        bar->setValue(requested);
        return track && track->verticalScrollBar()->value()!=before;
    }
    bool ownsGrab() const {
        return track && track->scene() && clip &&
            TimelineClipSelection::container(track->scene()->mouseGrabberItem())==clip;
    }
private:
    QPointer<QGraphicsView> track;
    QPointer<QGraphicsObject> clip;
    QRect limits,scrollLimits;
    double scale=1.;
};
}
