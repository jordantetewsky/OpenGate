// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkeridentity.h"
#include "../../core/markerpaintlayer.h"
#include "../../core/timelinecontentviewport.h"
#include "../../core/timelinemovingdamage.h"

namespace Unbound {
// Read only live native marker items. Both Edit layouts use the same root
// scene; the OpenGate viewport additionally maps header width and scale.
class NativeEditMarkerProjection {
public:
    explicit NativeEditMarkerProjection(QGraphicsView *root)
        :root(root),viewport(dynamic_cast<TimelineContentViewport *>(root->parentWidget())) {}
    QWidget *surface() const {return viewport?viewport->presentation():root->viewport();}
    MarkerPresentation collect(const QString &timeline) const {
        MarkerPresentation result;
        if(!root->scene() || timeline.isEmpty())return result;
        const auto items=root->scene()->items();
        if(viewport)result.tracks=viewport->visibleTracks();
        else {
            const auto layout=TimelineTrackHeaderLayout::discover(root,items);
            result.tracks=root->viewport()->rect();
            result.tracks.setLeft(qRound(layout.nativeWidth));
            if(!layout.sectionTops.isEmpty())result.tracks.setTop(qRound(layout.firstTrackTop));
            if(!layout.horizontalBar.isEmpty())result.tracks.setBottom(qRound(layout.horizontalBar.top())-1);
        }
        const auto visit=[&](QGraphicsView *view,const QList<QGraphicsItem *> &items) {
            for(auto *item:items) {
                if(view==root && TimelineMovingDamage::isCursorCandidate(*root,*item))
                    result.playhead+=project(item->sceneBoundingRect());
                auto *object=item->toGraphicsObject();
                if(!object || !object->isVisible())continue;
                const bool clip=object->inherits("UiTiClipContainer");
                if(!clip && !object->inherits("UiTiMarkerItem"))continue;
                const auto scene=TimelineClipSelection::rootBounds(root,view,object->sceneBoundingRect());
                if(scene.isEmpty())continue;
                const auto bounds=project(scene);
                if(clip){result.clips+=bounds;continue;}
                const auto native=MacNativeMarkerIdentity::editMarker(object);
                if(!native)continue;
                QString clipId;
                if(auto *container=TimelineClipSelection::container(object)) {
                    clipId=MacNativeMarkerIdentity::clipId(container);
                    if(clipId.isEmpty())continue;
                } else if(view!=root)continue;
                auto head=bounds.boundingRect();
                if(head.isEmpty())continue;
                // Only the leading glyph owns the line. Keep the entire
                // range for paint, including the portion behind the header.
                const auto full=viewport?viewport->unclippedTrackBounds(scene):
                                         root->viewportTransform().mapRect(scene);
                const bool duration=full.width()>full.height()*2;
                const auto visible=head.intersected(surface()->rect());
                if(duration)head=full.toAlignedRect();
                const int glyphHeight=qMin(head.height(),qRound(16*(viewport?viewport->headerScale():1.)));
                const int glyphWidth=qMin(head.width(),qRound(glyphHeight*.8));
                const int left=duration ? head.left() : head.center().x()-glyphWidth/2;
                head=QRect(left,head.bottom()-glyphHeight+1,glyphWidth,glyphHeight);
                MarkerProjection marker{{timeline,clipId,native->frame},head,native->color};
                if(duration) {
                    marker.duration=full;
                    marker.visibleDuration=visible;
                    if(!visible.contains(head.center()))marker.head={};
                }
                result.markers.append(marker);
            }
        };
        visit(root,items);
        for(auto *nested:TimelineClipSelection::views(root))
            if(nested!=root && nested->scene())visit(nested,nested->items(nested->viewport()->rect()));
        return result;
    }
    std::optional<MarkerProjection> target(const QString &timeline) const {
        if(!root->scene())return {};
        const auto selected=TimelineClipSelection::selected(root);
        if(selected.size()>1)return {};
        const auto clipId=selected.isEmpty()?QString{}:MacNativeMarkerIdentity::clipId(selected.first().object);
        if(!selected.isEmpty() && clipId.isEmpty())return {};
        const auto presentation=collect(timeline);
        std::optional<MarkerProjection> found;
        for(const auto &cursor:presentation.playhead) {
            for(const auto &marker:presentation.markers) {
                if(marker.anchor.clip!=clipId || qAbs(cursor.center().x()-marker.head.center().x())>2)continue;
                if(found && found->anchor.frame!=marker.anchor.frame)return {};
                found=marker;
            }
        }
        return found;
    }
private:
    QGraphicsView *root;
    TimelineContentViewport *viewport;
    QRegion project(const QRectF &bounds) const {
        return viewport ? viewport->projectGlyph(bounds)
                        : QRegion(root->viewportTransform().mapRect(bounds).toAlignedRect());
    }
};
}
