// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkerboxes.h"
#include "nativemarkerpaintprobe.h"
#include "nativeruleredithistory.h"
#include "../../core/markerhover.h"
#include "../../core/rulermarkerselection.h"
#include <memory>
#include <utility>

namespace Unbound {
// One presentation and one placement store per sequence. The native view
// owns the surface. Switching focus never transfers a pinned box to a sibling.
class NativeMarkerPanes : public QObject {
public:
    struct Pane {
        NativeMarkerBoxes boxes;
        RulerMarkerPersistence persistence;
        NativeRulerEditHistory trim;
        NativeMarkerSwatches swatches;
        RulerMarkerSelection selection;
        QPointer<QGraphicsView> view;
        QPointer<QGraphicsScene> scene;
        QPointer<MarkerPaintLayer> layer;
        QPointer<MarkerHover> hover;
        QString timeline;
        bool pending=false,full=false;
        QRegion damage;
        std::optional<NativeEditMarkerProjection::Mapping> mapping;
        NativeMarkerPaintProbe probe{boxes.placement()};
        Pane(MarkerPaintStore &records,const QString &id,const std::shared_ptr<MarkerBoxFields> &fields)
            :boxes(fields),persistence(records,boxes.placement()),trim(persistence),timeline(id) {
            swatches.select(id);
        }
        ~Pane() {detach();}
        void detach() {
            probe.detach();
            mapping.reset();
            pending=false;
            full=false;
            damage={};
            boxes.suspend(timeline);
            delete layer.data();
            view=nullptr;
            scene=nullptr;
        }
        void attach(QGraphicsView *next,MarkerPaintStore &records,MarkerPaintAudit &audit) {
            auto *surface=NativeEditMarkerProjection(next).surface();
            if(layer && view==next && scene==next->scene() && layer->parentWidget()==surface)return;
            detach();
            view=next;
            scene=next->scene();
            auto owner=NativeEditTiming::sequence(next);
            if(!owner && timeline==MacNativeMarkerIdentity::timeline())owner=MacNativeActiveTimeline::sequence();
            boxes.bind(owner);
            const auto clip=surface==next->viewport()?MarkerPaintLayer::CursorClip::WidgetMask:
                                                       MarkerPaintLayer::CursorClip::PaintOnly;
            layer=new MarkerPaintLayer(surface,records,&audit,clip);
            probe.attach(view,layer);
            hover=new MarkerHover(*layer,boxes.placement());
            hover->content=[owner](const MarkerProjection &marker){
                return NativeMarkerBoxes::fields(marker,NativeEditMarkerText(owner).nominalRate());
            };
            hover->timestamp=[this](const MarkerAnchor &anchor,const QString &time){boxes.timestamp(anchor,time);};
            hover->alreadyOpen=[this](const MarkerAnchor &anchor){return boxes.contains(anchor);};
            hover->grabbed=[this](const MarkerProjection &marker,MarkerBox *box){
                if(layer)boxes.promote(*layer,marker,box);
            };
        }
        void present(MarkerPresentation frame,const MarkerFrameAxis &axis,bool force,bool moving=false,int offset=0) {
            if(!layer)return;
            mapping=NativeEditMarkerProjection(view).mapping();
            selection.project(frame);
            boxes.previewText(frame);
            layer->present(std::move(frame),force);
            boxes.present(*layer,timeline,axis,moving,offset);
            probe.projected(*mapping,false);
            if(hover)hover->refresh();
        }
        bool updatePlayhead(const QRegion &region) {
            if(!mapping || !NativeEditMarkerProjection(view).updatePlayhead(*layer,region,*mapping))return false;
            if(boxes.active())boxes.occlusion(layer->current());
            probe.projected(*mapping,true);
            return true;
        }
        void setPreviewOrder(bool first) {
            layer->setPreviewOrder(first);
            boxes.placement().setPreviewOrder(first);
        }
    };
    NativeMarkerPanes(MarkerPaintStore &records,MarkerPaintAudit &audit,
                      QString fieldsPath=settingsProfilePath("MarkerBoxFields.json"))
        :records(records),audit(audit),fields(std::make_shared<MarkerBoxFields>(std::move(fieldsPath))) {}
    std::function<void(Pane &)> connected;
    std::function<void()> viewsChanged;
    Pane *find(const QString &id) const {return panes.value(id).get();}
    void clearSelections() {
        for(const auto &pane:panes) {
            pane->selection.clear();
            if(pane->layer)pane->layer->selectRuler(pane->timeline,{});
        }
    }
    void suspend() {
        for(const auto &pane:panes)if(pane->view || pane->layer)pane->detach();
    }
    Pane *activate(QGraphicsView *view,const QString &id,bool notesFirst) {
        if(!view || !view->scene() || id.isEmpty())return nullptr;
        const auto identity=NativeEditTiming::sequenceId(view);
        if(!identity.isNull() && identity!=QUuid(id))return nullptr;
        auto *pane=ensure(view,id);
        pane->pending=false;
        pane->damage={};
        pane->full=false;
        pane->setPreviewOrder(notesFirst);
        return pane;
    }
    // A blank Select Timeline tab has no command target. Its siblings are
    // still visible Edit views and retain their own marker presentations.
    Pane *synchronize(const QString &page,const QString &active,bool notesFirst,
                      QUuid (*identify)(QGraphicsView *)=NativeEditTiming::sequenceId) {
        if(page!="edit") {
            suspend();
            return nullptr;
        }
        QHash<QString,QGraphicsView *> visible;
        QSet<QString> ambiguous;
        QGraphicsView *unidentified=nullptr;
        int count=0;
        for(auto *widget:QApplication::allWidgets()) {
            if(widget->objectName()!="m_TiTimelineView" || !widget->isVisible())continue;
            auto *view=qobject_cast<QGraphicsView *>(widget);
            if(!view || !view->scene())continue;
            ++count;
            const auto uid=identify(view);
            if(uid.isNull())unidentified=view;
            else {
                const auto id=uid.toString(QUuid::WithoutBraces);
                if(visible.contains(id))ambiguous.insert(id);
                else visible.insert(id,view);
            }
        }
        // Older builds can identify the current document but not its view.
        // Only a single unambiguous visible view is eligible for that fallback.
        if(count==1 && unidentified && !active.isEmpty())visible.insert(active,unidentified);
        for(const auto &id:ambiguous)visible.remove(id);
        for(auto it=panes.begin();it!=panes.end();) {
            if(!visible.contains(it.key())) {
                // A tab can temporarily leave the visible strip. Keep its live
                // history owner through focus changes while its sequence exists.
                if(!it.value()->boxes.hasSequence()) {
                    it=panes.erase(it);
                    continue;
                }
                if(it.value()->view || it.value()->layer)it.value()->detach();
            }
            ++it;
        }
        for(auto it=visible.cbegin();it!=visible.cend();++it) {
            auto *pane=activate(it.value(),it.key(),notesFirst);
            if(pane && it.key()!=active)update(*pane);
        }
        return visible.contains(active)?find(active):nullptr;
    }
    void setPreviewOrder(bool notesFirst) {
        for(const auto &pane:panes)if(pane->layer) {
            pane->setPreviewOrder(notesFirst);
            pane->layer->present(pane->layer->current(),true);
        }
    }
    bool observe(QWidget *widget,QEvent *event,QGraphicsView *primary) {
        if(panes.size()<2 && primary)return false;
        auto *parent=widget->parentWidget();
        if(widget->objectName()!="openGateTimelineContentLayer" && widget->objectName()!="m_TiTimelineView" &&
           (!parent || parent->objectName()!="m_TiTimelineView"))return false;
        for(const auto &pane:panes) {
            auto *view=pane->view.data();
            if(!view || view==primary || !pane->layer)continue;
            auto *surface=pane->layer->parentWidget();
            if(widget!=surface && widget!=view && widget!=view->viewport())continue;
            if(event->type()!=QEvent::Paint && event->type()!=QEvent::Resize)return false;
            if(pane->scene!=view->scene()) {
                if(viewsChanged)viewsChanged();
                return true;
            }
            if(event->type()==QEvent::Paint && widget==surface)
                pane->damage+=static_cast<QPaintEvent *>(event)->region();
            else pane->full=true;
            if(pane->pending)return true;
            pane->pending=true;
            QTimer::singleShot(0,this,[this,id=pane->timeline]{
                auto *pane=find(id);
                if(!pane || !pane->pending)return;
                pane->pending=false;
                const auto region=std::exchange(pane->damage,QRegion{});
                const bool full=std::exchange(pane->full,false);
                if(!pane->view || !pane->view->isVisible() || !pane->layer || pane->scene!=pane->view->scene())return;
                if(NativeEditTiming::sequenceId(pane->view)!=QUuid(id)) {
                    if(viewsChanged)viewsChanged();
                    return;
                }
                if(full || !pane->updatePlayhead(region))update(*pane);
            });
            return true;
        }
        return false;
    }
private:
    MarkerPaintStore &records;
    MarkerPaintAudit &audit;
    std::shared_ptr<MarkerBoxFields> fields;
    QHash<QString,std::shared_ptr<Pane>> panes;
    Pane *ensure(QGraphicsView *view,const QString &id) {
        auto &pane=panes[id];
        if(!pane) {
            pane=std::make_shared<Pane>(records,id,fields);
            if(connected)connected(*pane);
        }
        pane->attach(view,records,audit);
        return pane.get();
    }
    static void update(Pane &pane) {
        MarkerFrameAxis axis;
        auto projection=NativeEditMarkerProjection(pane.view).collect(pane.timeline,
                                  pane.boxes.active()?&axis:nullptr,&pane.swatches);
        // An inactive view can redraw during a native tab change. Its
        // snapshot is not an edit and must not rewrite saved colors.
        if(!pane.persistence.tracking(pane.timeline))
            if(const auto snapshot=pane.boxes.source().snapshot())
                pane.persistence.acknowledge(pane.timeline,*snapshot);
        pane.present(std::move(projection),axis,false);
    }
};
}
