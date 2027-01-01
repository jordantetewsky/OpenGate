// SPDX-License-Identifier: MIT
#pragma once
#include <QScrollBar>
#include "../../core/timelinecontentviewport.h"
#include "../../core/timelineclipselection.h"

namespace Unbound {
// Translate the visible timeline point through the same presentation as mouse
// input, then follow Resolve's nested graphics views to the native clip.
class TrackpadClipDragTarget {
public:
    struct Start {
        QWidget *surface=nullptr;
        QPoint global;
        QPoint destination{};
        int rowHeight=0;
        QPointer<QGraphicsView> track;
        QPointer<QGraphicsObject> clip;
    };
    static Start selectedStart(QWidget *widget,QPoint global,const QVector<TimelineClipSelection::Clip> &selection,
                               int direction=0) {
        auto *target=surface(widget,global,false);
        if(selection.isEmpty())return {};
        if(!target)for(auto *parent=widget;parent;parent=parent->parentWidget()) {
            if(parent->objectName()=="frameConformTimelines" || parent->objectName()=="frameEditTimelinesContainer") {
                target=parent;
                break;
            }
        }
        if(!target)return {};
        if(target->objectName()!="openGateTimelineContentLayer" &&
           (!target->parentWidget() || target->parentWidget()->objectName()!="m_TiTimelineView")) {
            QWidget *candidate=nullptr;
            for(const auto &clip:selection) {
                if(!clip.timeline || !clip.object || !clip.object->isVisible())continue;
                auto *display=TimelineContentViewport::displayFor(clip.timeline);
                if(!display || !display->isVisible() || !target->isAncestorOf(display))continue;
                if(candidate && candidate!=display)return {};
                candidate=display;
            }
            if(!candidate)return {};
            target=candidate;
        }
        const auto *host=dynamic_cast<TimelineContentViewport *>(target->parentWidget());
        Start best;
        int distance=std::numeric_limits<int>::max();
        bool video=false;
        for(const auto &clip:selection) {
            auto *view=clip.timeline.data();
            if(!view || !clip.surface || !clip.object || !clip.object->isVisible() ||
               TimelineContentViewport::displayFor(view)!=target)continue;
            const auto nativeBounds=clip.surface->viewportTransform().mapRect(clip.object->sceneBoundingRect());
            const auto localBounds=nativeBounds.intersected(clip.surface->viewport()->rect());
            if(localBounds.isEmpty())continue;
            const auto bounds=TimelineClipSelection::rootBounds(view,clip.surface,
                clip.surface->viewportTransform().inverted().mapRect(localBounds));
            if(bounds.isEmpty())continue;
            const auto visible=host?host->projectGlyph(bounds).intersected(host->visibleTracks()).boundingRect():
                view->viewportTransform().mapRect(bounds).toAlignedRect().intersected(target->rect());
            if(visible.width()<3 || visible.height()<3)continue;
            const bool isVideo=clip.surface->objectName().contains("Video",Qt::CaseInsensitive);
            if(video && !isVideo)continue;
            const auto cursor=target->mapFromGlobal(global);
            const auto center=visible.center();
            const int dx=visible.width()/4,dy=visible.height()/4;
            // A playhead or a trim handle can cover a selected clip's center.
            // Probe only interior points, once at drag start.
            const auto interior=visible.adjusted(dx,dy,-dx,-dy);
            const QPoint candidates[]{interior.contains(cursor)?cursor:center,center,
                                      center+QPoint(dx,0),center-QPoint(dx,0),
                                      center+QPoint(0,dy),center-QPoint(0,dy),
                                      interior.topLeft(),interior.topRight(),interior.bottomLeft(),interior.bottomRight()};
            QPoint at;
            bool found=false;
            for(const auto &point:candidates) {
                at=target->mapToGlobal(point);
                const auto native=host?host->nativePoint(point):QPointF(point);
                const auto rootPoint=view->viewportTransform().inverted().map(native);
                const auto local=localBounds.topLeft()+rootPoint-bounds.topLeft();
                if(!localBounds.contains(local))continue;
                if(hit(clip.surface,local.toPoint(),&selection,clip.object)){found=true;break;}
            }
            if(!found)continue;
            const auto delta=(at-global).manhattanLength();
            if(isVideo==video && delta>=distance)continue;
            video=isVideo;
            best={target,at,{},0,clip.surface,clip.object};
            distance=delta;
        }
        if(best.surface) {
            auto *view=host?host->nativeView():qobject_cast<QGraphicsView *>(target->parentWidget());
            if(view)best.destination=adjacent(*view,*target,host,best.global,direction,&best.rowHeight);
            if(direction && best.destination.isNull() && best.track && best.rowHeight>0) {
                const auto *bar=best.track->verticalScrollBar();
                const bool room=direction<0?bar->value()>bar->minimum():bar->value()<bar->maximum();
                if(room)best.destination=best.global+QPoint(0,direction*best.rowHeight);
            }
        }
        return best;
    }
    static QPoint nextTrack(QWidget *target,QPoint global,int direction) {
        auto *host=dynamic_cast<TimelineContentViewport *>(target->parentWidget());
        auto *view=host?host->nativeView():qobject_cast<QGraphicsView *>(target->parentWidget());
        int height=0;
        return view?adjacent(*view,*target,host,global,direction,&height):QPoint{};
    }
    static QWidget *surface(QWidget *widget, QPoint global, bool requireClip,
                            const QVector<TimelineClipSelection::Clip> *selection=nullptr) {
        for(auto *parent=widget;parent;parent=parent->parentWidget()) {
            if(parent->objectName()=="openGateTimelineContentLayer") {
                auto *host=dynamic_cast<TimelineContentViewport *>(parent->parentWidget());
                if(!host)return nullptr;
                const auto point=host->nativePoint(parent->mapFromGlobal(global)).toPoint();
                return !requireClip || hit(host->nativeView(),point,selection) ? parent : nullptr;
            }
            if(parent->objectName()=="m_TiTimelineView") {
                auto *view=qobject_cast<QGraphicsView *>(parent);
                if(!view)return nullptr;
                auto *viewport=view->viewport();
                return !requireClip || hit(view,viewport->mapFromGlobal(global),selection) ? viewport : nullptr;
            }
            if(!requireClip && parent->objectName()=="frameTimelineTracksContainer")return parent;
        }
        return nullptr;
    }
private:
    // Use the actual row heights, including unequal heights and a scaled
    // presentation. A video drag must never cross into the audio section.
    static QPoint adjacent(QGraphicsView &view,QWidget &target,const TimelineContentViewport *host,
                           QPoint global,int direction,int *rowHeight) {
        const auto layout=TimelineTrackHeaderLayout::discover(&view);
        const auto local=target.mapFromGlobal(global);
        const double y=host?host->nativePoint(local).y():local.y();
        const TimelineNativeTrackRows::Row *source=nullptr;
        for(const auto &row:layout.nativeHeaderRows) {
            if(y<row.viewportBounds.top() || y>=row.viewportBounds.bottom())continue;
            if(source)return {};
            source=&row;
        }
        if(!source)return {};
        const TimelineNativeTrackRows::Row *next=nullptr;
        double nearest=std::numeric_limits<double>::max();
        for(const auto &row:layout.nativeHeaderRows) {
            if(row.section!=source->section)continue;
            const auto distance=direction*(row.unclippedBounds.center().y()-source->unclippedBounds.center().y());
            if(distance>0 && distance<nearest){next=&row;nearest=distance;}
        }
        const auto scale=host?host->contentScale():1.;
        *rowHeight=qRound(source->viewportBounds.height()*scale);
        if(!direction)return {};
        const auto tracks=host?host->visibleTracks():target.rect();
        if(!next) {
            // Let Resolve create a track through its normal drop into the
            // empty video space. Never send the drop into the ruler or audio.
            if(direction>=0 || !source->section || !source->section->widget() ||
               !source->section->widget()->objectName().contains("Video",Qt::CaseInsensitive))return {};
            const int edge=qRound(source->viewportBounds.top()*scale);
            const int top=qMax(tracks.top(),qRound(layout.firstTrackTop*scale));
            if(edge-top<8)return {};
            return target.mapToGlobal({local.x(),qMax(top+4,edge-qRound(source->viewportBounds.height()*scale/2))});
        }
        const QPoint drop(local.x(),qRound(next->viewportBounds.center().y()*scale));
        return tracks.contains(drop) && direction*(drop.y()-local.y())>0?target.mapToGlobal(drop):QPoint{};
    }
    static bool hit(QGraphicsView *view, QPoint point, const QVector<TimelineClipSelection::Clip> *selection,
                    QGraphicsObject *expected=nullptr) {
        for(int depth=0;view && depth<8;++depth) {
            if(!view->viewport()->rect().contains(point))return false;
            QGraphicsItem *item=nullptr;
            for(auto *candidate:view->items(point)) {
                if(auto *clip=TimelineClipSelection::container(candidate)) {
                    if(expected)return clip==expected;
                    if(!selection)return true;
                    for(const auto &selected:*selection)if(selected.object==clip)return true;
                    return false;
                }
                if(qgraphicsitem_cast<QGraphicsProxyWidget *>(candidate)) {
                    item=candidate;
                    break;
                }
                // A decorative item can advertise LeftButton and still ignore
                // the press. Check the actual grabber after Qt dispatches it.
            }
            auto *proxy=qgraphicsitem_cast<QGraphicsProxyWidget *>(item);
            if(!proxy)return false;
            auto *nested=qobject_cast<QGraphicsView *>(proxy->widget());
            if(!nested)return false;
            const auto local=proxy->mapFromScene(view->mapToScene(point)).toPoint();
            point=nested->viewport()->mapFrom(nested,local);
            view=nested;
        }
        return false;
    }
};
}
