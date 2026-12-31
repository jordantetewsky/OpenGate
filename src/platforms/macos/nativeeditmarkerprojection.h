// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkeridentity.h"
#include "nativeeditmarkertext.h"
#include "nativeeditcliptiming.h"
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
    struct Mapping {
        QTransform transform;
        QRect tracks;
        QSize extent;
        qreal scale;
        int scroll=0;
        MarkerFrameAxis ruler;
        bool operator==(const Mapping &other) const {
            return transform==other.transform && tracks==other.tracks &&
                   extent==other.extent && scale==other.scale && scroll==other.scroll && ruler==other.ruler;
        }
    };
    Mapping mapping() const {
        const auto tracks=viewport?viewport->visibleTracks():root->viewport()->rect();
        return {root->viewportTransform(),tracks,surface()->size(),viewport?viewport->contentScale():1.,
                root->horizontalScrollBar()->value(),rulerAxis(root,tracks)};
    }
    QRectF clipBounds(const TimelineClipSelection::Clip &clip) const {
        if(!clip.object || !clip.surface)return {};
        const auto scene=TimelineClipSelection::rootBounds(root,clip.surface,clip.object->sceneBoundingRect());
        return viewport?viewport->unclippedTrackBounds(scene):root->viewportTransform().mapRect(scene);
    }
    QRegion playhead(const QList<QGraphicsItem *> &items,QString *source=nullptr) const {
        // Geometry identifies damage, not ownership. A full-height guide can
        // have the same bounds as a needle, even when the playhead is offscreen.
        const auto native=NativeEditTiming::needleItem(root);
        const auto *needle=TimelinePlayhead::needle(items,native);
        if(source)*source="none";
        if(needle) {
            if(!TimelinePlayhead::visible(*root,*needle))return {};
            if(source)*source=quintptr(needle)==native?"scene-needle":"needle";
            return cursorRegion(*needle);
        }
        if(native)return {};
        const auto tracks=viewport?viewport->visibleTracks():root->viewport()->rect();
        const auto axis=rulerAxis(root,tracks);
        if(!axis.valid)return {};
        const auto frame=NativeEditTiming::displayedFrame(root);
        if(!frame)return {};
        const auto x=axis.position(*frame);
        if(!x || *x<tracks.left() || *x>tracks.right()+1)return {};
        const int ruler=viewport?tracks.top():qRound(32.);
        QRegion match;
        for(auto *item:items) {
            if(!TimelineMovingDamage::isCursorCandidate(*root,*item))continue;
            const auto cursor=cursorRegion(*item);
            if(cursor.isEmpty() || cursor.top()>ruler || qAbs(QRectF(cursor).center().x()-*x)>2.)continue;
            if(!match.isEmpty())return {};
            match=cursor;
        }
        if(source && !match.isEmpty())*source="ruler";
        return match;
    }
    bool updatePlayhead(MarkerPaintLayer &layer,const QRegion &damage,const Mapping &previous) const {
        if(!root->scene() || damage.isEmpty() || layer.parentWidget()!=surface())return false;
        // A pan may deliver the cursor strips before the rest of the scene.
        // The last full projection must still match the visible coordinates.
        if(!(mapping()==previous))return false;
        const auto current=playhead(root->scene()->items());
        const auto old=layer.current().playhead;
        if(current==old)return false;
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
                               NativeMarkerSwatches *swatches=nullptr,QSet<qint64> *rulerFrames=nullptr) const {
        MarkerPresentation result;
        if(!root->scene() || timeline.isEmpty())return result;
        const auto sequence=NativeEditTiming::sequence(root);
        if(sequence && QUuid(sequence->property("UniqueSequenceId").toString())!=QUuid(timeline))return result;
        const auto items=root->scene()->items();
        result.playhead=playhead(items);
        std::optional<NativeEditMarkerText> text;
        const auto readText=[&] {
            if(text)return;
            if(sequence)text.emplace(sequence);
            else if(timeline==MacNativeMarkerIdentity::timeline())text.emplace();
            else text.emplace(QPointer<QObject>{});
        };
        if(viewport)result.tracks=viewport->visibleTracks();
        else {
            const auto layout=TimelineTrackHeaderLayout::discover(root,items);
            result.tracks=root->viewport()->rect();
            result.tracks.setLeft(qRound(layout.nativeWidth));
            if(!layout.sectionTops.isEmpty())result.tracks.setTop(qRound(layout.firstTrackTop));
            if(!layout.horizontalBar.isEmpty())result.tracks.setBottom(qRound(layout.horizontalBar.top())-1);
        }
        if(axis)*axis=rulerAxis(root,result.tracks);
        // Prefer ruler geometry. If it disappears during a pan, sample the
        // widest visible clip once to avoid native model reads per clip.
        QGraphicsObject *referenceClip=nullptr;
        QRectF referenceBounds;
        const auto visit=[&](QGraphicsView *view,const QList<QGraphicsItem *> &items) {
            for(auto *item:items) {
                auto *object=item->toGraphicsObject();
                if(!object || !object->isVisible())continue;
                const bool clip=object->inherits("UiTiClipContainer");
                const bool scrollbar=object->inherits("UiTiScrollBarItem");
                if(!clip && !scrollbar && !object->inherits("UiTiMarkerItem"))continue;
                const auto scene=TimelineClipSelection::rootBounds(root,view,object->sceneBoundingRect());
                if(scene.isEmpty())continue;
                const auto bounds=project(scene);
                if(scrollbar) {
                    result.scrollbars+=bounds.intersected(result.tracks);
                    continue;
                }
                if(clip && axis && !axis->step && !bounds.isEmpty() && scene.width()>referenceBounds.width()) {
                    referenceClip=object;
                    referenceBounds=scene;
                }
                if(clip){result.clips+=bounds;continue;}
                const auto native=MacNativeMarkerIdentity::editMarker(object);
                if(!native)continue;
                QString clipId;
                if(auto *container=TimelineClipSelection::container(object)) {
                    clipId=MacNativeMarkerIdentity::clipId(container);
                    if(clipId.isEmpty())continue;
                } else if(view!=root)continue;
                else if(rulerFrames)rulerFrames->insert(native->frame);
                auto visible=bounds.boundingRect().intersected(surface()->rect());
                if(clipId.isEmpty() && !result.tracks.isEmpty())
                    visible=visible.intersected(QRect(result.tracks.left(),0,result.tracks.width(),surface()->height()));
                if(visible.isEmpty() && (!axis || !clipId.isEmpty()))continue;
                // Keep the full range for both boundaries and the gradient.
                const auto full=viewport?viewport->unclippedTrackBounds(scene):
                                         root->viewportTransform().mapRect(scene);
                if(axis && !axis->step && clipId.isEmpty() && visible.isEmpty()) {
                    readText();
                    const auto fields=text->read(*object);
                    const auto inset=qMin(full.height()*.5,full.width()*.25);
                    const bool range=full.width()>full.height()*2;
                    const auto x=range?full.left()+inset:full.center().x();
                    axis->observe(native->frame,x,fields.duration,range?full.width()-2*inset:0);
                }
                if(visible.isEmpty())continue;
                auto marker=MarkerProjection::fromBounds({timeline,clipId,native->frame},
                    native->color,full,visible,viewport?viewport->contentScale():1.);
                marker.text=MarkerText::fromTooltip(item->toolTip());
                if(clipId.isEmpty() && (marker.text==MarkerText{} || marker.native.isEmpty() || !marker.duration.isEmpty())) {
                    readText();
                    const auto fields=text->read(*object);
                    if(marker.text.name.isEmpty() && marker.text.notes.isEmpty()) {
                        marker.text.name=fields.text.name;
                        marker.text.notes=fields.text.notes;
                    }
                    // A graphics item can temporarily carry the stock pixmap
                    // from its old position. The sequence tag owns the color.
                    if(!fields.color.isEmpty())marker.native=fields.color;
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
        if(axis && axis->valid && !result.playhead.isEmpty()) {
            const auto frame=NativeEditTiming::displayedFrame(root);
            if(frame && *frame!=axis->origin)
                axis->observe(*frame,result.playhead.boundingRect().center().x());
        }
        for(auto *nested:TimelineClipSelection::views(root))
            if(nested!=root && nested->scene())visit(nested,nested->items(nested->viewport()->rect()));
        if(referenceClip && !axis->step) {
            const auto target=MacClipColor::Target::capture(referenceClip);
            const auto span=target?NativeEditClipTiming::read(*target):std::nullopt;
            if(span && !span->start.fraction && !span->duration.fraction &&
               span->duration.frame>0 && span->duration.frame<INT_MAX) {
                const auto full=viewport?viewport->unclippedTrackBounds(referenceBounds):
                                         root->viewportTransform().mapRect(referenceBounds);
                if(full.width()>1)axis->observe(span->start.frame,full.left(),span->duration.frame+1,full.width());
            }
        }
        return result;
    }
    static MarkerFrameAxis rulerAxis(QGraphicsView *view,const QRect &tracks) {
        const auto ruler=NativeEditTiming::ruler(view);
        if(!ruler)return {};
        const auto *viewport=dynamic_cast<TimelineContentViewport *>(view->parentWidget());
        const qreal factor=viewport?viewport->contentScale():1.;
        return MarkerFrameAxis::ruler(ruler->frame,tracks.left()+ruler->offset*factor,
                                      ruler->pixelsPerFrame*factor);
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
    QRect cursorRegion(const QGraphicsItem &item) const {
        const auto bounds=project(item.sceneBoundingRect()).boundingRect().intersected(surface()->rect());
        if(bounds.isEmpty())return {};
        const int width=qMin(bounds.width(),qMax(1,qRound(4*(viewport?viewport->contentScale():1.))));
        return QRect(qRound(QRectF(bounds).center().x())-width/2,bounds.top(),width,bounds.height());
    }
    QRegion project(const QRectF &bounds) const {
        return viewport ? viewport->projectGlyph(bounds)
                        : QRegion(root->viewportTransform().mapRect(bounds).toAlignedRect());
    }
};
}
