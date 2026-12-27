// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkeridentity.h"
#include "nativeeditmarkertext.h"
#include "nativemarkerswatches.h"
#include "../../core/markerpaintlayer.h"
#include "../../core/markerboxsession.h"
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
    QRectF clipBounds(const TimelineClipSelection::Clip &clip) const {
        if(!clip.object || !clip.surface)return {};
        const auto scene=TimelineClipSelection::rootBounds(root,clip.surface,clip.object->sceneBoundingRect());
        return viewport?viewport->unclippedTrackBounds(scene):root->viewportTransform().mapRect(scene);
    }
    std::optional<qint64> rulerCursor(const QString &timeline) const {
        MarkerFrameAxis axis;
        const auto current=collect(timeline,&axis);
        const auto x=rulerPlayhead(current.tracks);
        if(!x || !axis.valid)return {};
        if(auto frame=axis.frame(*x))return frame;
        // A lone point marker needs only an ordering comparison.
        return *x<=axis.x+.5?axis.origin:axis.origin+1;
    }
    std::optional<qreal> rulerPlayhead(const QRect &tracks) const {
        if(!root->scene())return {};
        std::optional<qreal> candidate;
        // Scene order puts the foreground cursor ahead of track guides.
        // A guide confined to the tracks cannot identify the ruler position.
        for(auto *item:root->scene()->items()) {
            if(!TimelineMovingDamage::isCursorCandidate(*root,*item))continue;
            const auto bounds=project(item->sceneBoundingRect()).boundingRect();
            if(!bounds.intersects(tracks))continue;
            if(bounds.top()<tracks.top())return bounds.center().x();
            if(!candidate)candidate=bounds.center().x();
        }
        return candidate;
    }
    QRegion playhead(const QList<QGraphicsItem *> &items) const {
        QRegion result;
        for(auto *item:items) {
            if(!TimelineMovingDamage::isCursorCandidate(*root,*item))continue;
            const auto cursor=project(item->sceneBoundingRect()).boundingRect();
            const int width=qMin(cursor.width(),qRound(4*(viewport?viewport->contentScale():1.)));
            result+=QRect(cursor.center().x()-width/2,cursor.top(),width,cursor.height());
        }
        return result;
    }
    bool updatePlayhead(MarkerPaintLayer &layer,const QRegion &damage) const {
        if(!root->scene() || damage.isEmpty() || layer.parentWidget()!=surface())return false;
        const auto current=playhead(root->scene()->items());
        const auto old=layer.current().playhead;
        if(current==old || current.isEmpty() || old.isEmpty())return false;
        // Only use the fast path when the repaint is confined to the cursor
        // strips. Any other scene change still resolves marker text and clips.
        QRegion strips;
        const int margin=qCeil(16*(viewport?viewport->contentScale():1.));
        for(const auto &rect:old+current)
            strips+=QRect(rect.left()-margin,0,rect.width()+2*margin,surface()->height());
        if(!damage.subtracted(strips).isEmpty())return false;
        layer.movePlayhead(current);
        return true;
    }
    MarkerPresentation collect(const QString &timeline,MarkerFrameAxis *axis=nullptr,
                               NativeMarkerSwatches *swatches=nullptr) const {
        MarkerPresentation result;
        if(!root->scene() || timeline.isEmpty())return result;
        const auto items=root->scene()->items();
        result.playhead=playhead(items);
        std::optional<NativeEditMarkerText> text;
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
                auto visible=bounds.boundingRect().intersected(surface()->rect());
                if(clipId.isEmpty() && !result.tracks.isEmpty())
                    visible=visible.intersected(QRect(result.tracks.left(),0,result.tracks.width(),surface()->height()));
                if(visible.isEmpty() && (!axis || !clipId.isEmpty()))continue;
                // Keep the full range for both boundaries and the gradient.
                const auto full=viewport?viewport->unclippedTrackBounds(scene):
                                         root->viewportTransform().mapRect(scene);
                if(axis && clipId.isEmpty() && visible.isEmpty()) {
                    if(!text)text.emplace();
                    const auto fields=text->read(*object);
                    const auto inset=qMin(full.height()*.5,full.width()*.25);
                    const auto x=fields.duration>1?full.left()+inset:full.center().x();
                    axis->observe(native->frame,x,fields.duration,full.width()-2*inset);
                }
                if(visible.isEmpty())continue;
                auto marker=MarkerProjection::fromBounds({timeline,clipId,native->frame},
                    native->color,full,visible,viewport?viewport->contentScale():1.);
                marker.text=MarkerText::fromTooltip(item->toolTip());
                if(clipId.isEmpty() && (marker.text==MarkerText{} || marker.native.isEmpty() || !marker.duration.isEmpty())) {
                    if(!text)text.emplace();
                    const auto fields=text->read(*object);
                    if(marker.text.name.isEmpty() && marker.text.notes.isEmpty()) {
                        marker.text.name=fields.text.name;
                        marker.text.notes=fields.text.notes;
                    }
                    if(marker.native.isEmpty())marker.native=fields.color;
                    marker.frameCount=fields.duration;
                    if(auto clock=MarkerTimecode::parse(marker.text.time,text->nominalRate()))
                        marker.endTime=clock->end(marker.text.time,fields.duration);
                }
                alignDuration(marker,full,visible);
                if(clipId.isEmpty() && swatches && marker.native.isEmpty())
                    marker.swatch=swatches->color(*object,view->viewport(),marker.anchor.frame);
                if(axis && clipId.isEmpty()) {
                    const qreal x=marker.duration.isEmpty()?full.center().x():marker.duration.left();
                    axis->observe(marker.anchor.frame,x,marker.frameCount,marker.duration.width());
                }
                result.markers.append(std::move(marker));
            }
        };
        visit(root,items);
        for(auto *nested:TimelineClipSelection::views(root))
            if(nested!=root && nested->scene())visit(nested,nested->items(nested->viewport()->rect()));
        return result;
    }
    // The item's outer bounds include both handle margins. The time span
    // runs between the handle centers, even when one end is offscreen.
    static void alignDuration(MarkerProjection &marker,const QRectF &full,const QRectF &visible) {
        if(marker.duration.isEmpty())return;
        const qreal inset=qMin(full.height()*.5,full.width()*.25);
        marker.duration=full.adjusted(inset,0,-inset,0);
        marker.visibleDuration=marker.duration.intersected(visible);
        if(!marker.head.isEmpty())marker.head.moveCenter({marker.duration.left(),marker.head.center().y()});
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
                if(marker.anchor.clip!=clipId || marker.head.isEmpty())continue;
                const qreal x=marker.duration.isEmpty()?marker.head.center().x():marker.duration.left();
                if(qAbs(cursor.center().x()-x)>qMax(2.,marker.head.width()*.5))continue;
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
