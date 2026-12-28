// SPDX-License-Identifier: MIT
#pragma once
#include "nativerulermarkermove.h"
#include "nativeedittiming.h"
#include "nativerulermarkerselection.h"
#include "nativemarkerboxes.h"
#include "trackpadclipdragtarget.h"
#include "../../core/timelineclipdisplacement.h"
#include <QScopedValueRollback>
#include <algorithm>

namespace Unbound {
// A selected marker can also start the same native clip drag. Read the result
// after its release, so snapping, auto-scroll and rejected drops use Resolve's
// committed positions. Intermediate moves only update the visual offset.
class NativeRulerMarkerDrag : public QObject {
public:
    NativeRulerMarkerDrag(NativeRulerMarkerSelection &selection,MarkerPaintStore &store,NativeMarkerBoxes &boxes)
        :selection(selection),store(store),boxes(boxes) {}
    void cancel() {drag.reset();}
    bool active() const {return drag.has_value();}
    int project(MarkerPresentation &current,const QString &timeline) const {
        if(!drag || !drag->started || timeline!=drag->timeline)return 0;
        for(auto &marker:current.markers) {
            if(marker.anchor.clip.isEmpty() && drag->frames.contains(marker.anchor.frame))
                marker.translatePreview(drag->offset,current.tracks);
        }
        return drag->offset;
    }
    bool forwarding() const {return dispatching;}
    bool press(QGraphicsView *view,QWidget *receiver,QMouseEvent &event,bool fromMarker=false) {
        cancel();
        if(!view || selection.selected().isEmpty() || event.modifiers()!=Qt::NoModifier)return false;
        NativeEditMarkerProjection edit(view);
        if(receiver!=edit.surface())return false;
        const auto point=event.pos();
        const auto clips=TimelineClipSelection::selected(view);
        bool inside=fromMarker;
        for(const auto &clip:clips) {
            const auto bounds=edit.clipBounds(clip);
            if(bounds.contains(point))inside=true;
        }
        if(!inside || clips.isEmpty() || !NativeRulerMarkerMove::binding()) {
            logEvent("marker-selection.drag-unavailable",{{"clips",clips.size()},{"inside",inside}});
            return false;
        }
        const auto target=fromMarker?TrackpadClipDragTarget::selectedStart(receiver,receiver->mapToGlobal(point),clips):
                                     TrackpadClipDragTarget::Start{};
        if(fromMarker && target.surface!=receiver)return false;
        const auto timeline=MacNativeMarkerIdentity::timeline();
        if(!NativeEditTiming::playhead(view))return false;
        QVector<MacClipColor::Target> targets;
        for(const auto &clip:clips) {
            auto target=MacClipColor::Target::capture(clip.object);
            if(!target)break;
            targets.append(*target);
        }
        const auto before=positions(targets);
        if(timeline.isEmpty() || before.size()!=clips.size()) {
            logEvent("marker-selection.drag-unavailable",{{"clips",clips.size()},{"positions",before.size()}});
            return false;
        }
        drag=Drag{view,receiver,point,timeline,selection.selected(),std::move(targets),TimelineClipDisplacement(before)};
        logEvent("marker-selection.drag-begin",{{"clips",clips.size()},{"markers",drag->frames.size()},{"ruler",fromMarker}});
        if(fromMarker)drag->clipPress=target.global;
        else {
            // Preserve the original native press, including device and source.
            // The presentation router can send nested presses to the viewport.
            QScopedValueRollback<bool> guard(dispatching,true);
            QApplication::sendEvent(receiver,&event);
        }
        return true;
    }
    bool motion(QWidget *receiver,const QMouseEvent &event) {
        if(!drag || drag->receiver!=receiver || !(event.buttons()&Qt::LeftButton))return false;
        const auto offset=event.pos()-drag->press;
        if(!drag->started) {
            if(offset.manhattanLength()<QApplication::startDragDistance())return drag->clipPress.has_value();
            drag->started=true;
            if(drag->clipPress)send(receiver,QEvent::MouseButtonPress,*drag->clipPress);
        }
        if(!drag)return false;
        drag->offset=offset.x();
        if(!drag->clipPress)return false;
        send(receiver,QEvent::MouseMove,*drag->clipPress+QPoint(offset.x(),0));
        return true;
    }
    bool release(QWidget *receiver,QMouseEvent &event) {
        if(!drag || receiver!=drag->receiver)return false;
        const auto start=std::exchange(drag,{});
        if(start->clipPress && !start->started)return true;
        const auto deliver=[&]{
            if(start->clipPress)
                send(receiver,QEvent::MouseButtonRelease,*start->clipPress+QPoint(event.pos().x()-start->press.x(),0));
            else {
                QScopedValueRollback<bool> guard(dispatching,true);
                QApplication::sendEvent(receiver,&event);
            }
        };
        const bool valid=start->view && (event.pos()-start->press).manhattanLength()>=QApplication::startDragDistance() &&
                         start->timeline==MacNativeMarkerIdentity::timeline();
        const auto binding=valid?NativeRulerMarkerMove::binding():std::nullopt;
        if(!binding) {
            if(start->clipPress)deliver();
            return start->clipPress.has_value();
        }
        MacNativeHistory::HistoryCompound compound(*binding);
        if(!compound.begin("OpenGateMoveClipsAndMarkers","Move Clips and Markers")) {
            if(start->clipPress)deliver();
            return start->clipPress.has_value();
        }
        // Deliver the original release once inside the compound. Clear the
        // pending drag before dispatch so the nested event cannot open it again.
        deliver();
        const auto delta=displacement(*start);
        const bool applied=delta && (!*delta || (NativeRulerMarkerMove::move(start->timeline,start->frames,*delta) &&
                                                submit(compound,*start,*delta,*binding)));
        const bool committed=applied && compound.commit();
        compound.finish();
        const bool restored=committed || displacement(*start)==0;
        logEvent("marker-selection.move",{{"committed",committed && !compound.failed},{"restored",restored},
                 {"frames",double(delta.value_or(0))},{"markers",start->frames.size()},{"measured",bool(delta)}});
        return true;
    }
private:
    struct Drag {
        QPointer<QGraphicsView> view;
        QPointer<QWidget> receiver;
        QPoint press;
        QString timeline;
        QSet<qint64> frames;
        QVector<MacClipColor::Target> targets;
        TimelineClipDisplacement clips;
        std::optional<QPoint> clipPress{};
        bool started=false;
        int offset=0;
    };
    NativeRulerMarkerSelection &selection;
    MarkerPaintStore &store;
    NativeMarkerBoxes &boxes;
    std::optional<Drag> drag;
    bool dispatching=false;
    void send(QWidget *receiver,QEvent::Type type,QPoint global) {
        const auto local=receiver->mapFromGlobal(global);
        QMouseEvent event(type,local,receiver->window()->mapFromGlobal(global),global,
                          type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,
                          type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);
        QScopedValueRollback<bool> guard(dispatching,true);
        QApplication::sendEvent(receiver,&event);
    }
    static TimelineClipDisplacement::Positions positions(const QVector<MacClipColor::Target> &targets) {
        TimelineClipDisplacement::Positions result;
        for(const auto &target:targets) {
            const auto span=NativeEditTiming::clip(target);
            if(!span || target.id.isEmpty() || result.contains(target.id))return {};
            result.insert(target.id,{span->start.frame,span->duration.frame,span->start.fraction,span->duration.fraction});
        }
        return result;
    }
    static std::optional<qint64> displacement(const Drag &start) {
        if(!start.view || start.timeline!=MacNativeMarkerIdentity::timeline())return {};
        return start.clips.measure(positions(start.targets));
    }
    bool submit(MacNativeHistory::HistoryCompound &scope,const Drag &start,qint64 delta,
                const MacNativeHistory::Binding &binding) {
        const auto applied=std::make_shared<bool>(false);
        MacNativeHistory::HistoryAction action(binding);
        auto swap=[owner=QPointer<NativeRulerMarkerDrag>(this),timeline=start.timeline,
                   frames=start.frames,delta,applied](MacNativeHistory::UiActUpdates &) mutable noexcept {
            try {
                if(!owner || !owner->store.relocateRuler(timeline,frames,delta))return;
                auto order=frames.values();
                std::sort(order.begin(),order.end(),[delta](qint64 a,qint64 b){return delta>0?a>b:a<b;});
                QSet<qint64> next;
                for(auto frame:order) {
                    owner->boxes.relocated({timeline,{},frame},{timeline,{},frame+delta});
                    next.insert(frame+delta);
                }
                owner->selection.relocate(timeline,frames,delta);
                frames=std::move(next);
                delta=-delta;
                *applied=true;
            } catch(...) {}
        };
        return action.create("OpenGateMoveMarkerPaint","Move Marker Colors",swap) &&
               action.submit(scope.nativeStack()) && *applied;
    }
};
}
