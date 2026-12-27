// SPDX-License-Identifier: MIT
#pragma once
#include "nativerulermarkermove.h"
#include "nativerulermarkerselection.h"
#include "nativemarkerboxes.h"
#include "trackpadclipdragtarget.h"
#include "../../core/timelineclipdisplacement.h"
#include <QScopedValueRollback>
#include <algorithm>

namespace Unbound {
// A selected marker can also start the same native clip drag. Read the result
// after its release, so snapping, auto-scroll and rejected drops use Resolve's
// committed positions. Nothing runs on intermediate mouse moves.
class NativeRulerMarkerDrag : public QObject {
public:
    NativeRulerMarkerDrag(NativeRulerMarkerSelection &selection,MarkerPaintStore &store,NativeMarkerBoxes &boxes)
        :selection(selection),store(store),boxes(boxes) {}
    void cancel() {drag.reset();}
    bool forwarding() const {return dispatching;}
    bool press(QGraphicsView *view,QWidget *receiver,const QMouseEvent &event,bool fromMarker=false) {
        cancel();
        if(!view || selection.selected().isEmpty() || event.modifiers()!=Qt::NoModifier)return false;
        NativeEditMarkerProjection edit(view);
        if(receiver!=edit.surface())return false;
        const auto point=edit.surface()->mapFromGlobal(event.globalPos());
        const auto clips=TimelineClipSelection::selected(view);
        bool inside=fromMarker;
        for(const auto &clip:clips) {
            const auto bounds=edit.clipBounds(clip);
            if(bounds.adjusted(5,0,-5,0).contains(point))inside=true;
        }
        if(!inside || clips.isEmpty() || !NativeRulerMarkerMove::binding())return false;
        const auto target=fromMarker?TrackpadClipDragTarget::selectedStart(receiver,event.globalPos(),clips):
                                     TrackpadClipDragTarget::Start{};
        if(fromMarker && target.surface!=receiver)return false;
        const auto timeline=MacNativeMarkerIdentity::timeline();
        MarkerFrameAxis axis;
        edit.collect(timeline,&axis);
        TimelineClipDisplacement start(positions(edit,clips),axis);
        if(!start.valid()) {
            logEvent("marker-selection.drag-unavailable",{{"clips",clips.size()},{"scale",axis.step}});
            return false;
        }
        drag=Drag{view,receiver,event.globalPos(),timeline,selection.selected(),std::move(start)};
        if(fromMarker)drag->clipPress=target.global;
        return fromMarker;
    }
    bool motion(QWidget *receiver,const QMouseEvent &event) {
        if(!drag || !drag->clipPress || drag->receiver!=receiver || !(event.buttons()&Qt::LeftButton))return false;
        const auto offset=event.globalPos()-drag->press;
        if(!drag->started) {
            if(offset.manhattanLength()<QApplication::startDragDistance())return true;
            drag->started=true;
            send(receiver,QEvent::MouseButtonPress,*drag->clipPress);
        }
        if(drag)send(receiver,QEvent::MouseMove,*drag->clipPress+QPoint(offset.x(),0));
        return true;
    }
    bool release(QWidget *receiver,QMouseEvent &event) {
        if(!drag || receiver!=drag->receiver)return false;
        const auto start=std::exchange(drag,{});
        if(start->clipPress && !start->started)return true;
        const auto deliver=[&]{
            if(start->clipPress)
                send(receiver,QEvent::MouseButtonRelease,*start->clipPress+QPoint(event.globalPos().x()-start->press.x(),0));
            else QApplication::sendEvent(receiver,&event);
        };
        const bool valid=start->view && (event.globalPos()-start->press).manhattanLength()>=QApplication::startDragDistance() &&
                         start->frames==selection.selected() && start->timeline==MacNativeMarkerIdentity::timeline();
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
        logEvent("marker-selection.move",{{"committed",committed && !compound.failed},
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
        TimelineClipDisplacement clips;
        std::optional<QPoint> clipPress{};
        bool started=false;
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
    static TimelineClipDisplacement::Positions positions(const NativeEditMarkerProjection &edit,
                                                          const QVector<TimelineClipSelection::Clip> &clips) {
        TimelineClipDisplacement::Positions result;
        for(const auto &clip:clips)
            result.append({clip.object,MacNativeMarkerIdentity::clipId(clip.object),edit.clipBounds(clip)});
        return result;
    }
    static std::optional<qint64> displacement(const Drag &start) {
        if(!start.view || start.timeline!=MacNativeMarkerIdentity::timeline())return {};
        NativeEditMarkerProjection edit(start.view);
        MarkerFrameAxis axis;
        edit.collect(start.timeline,&axis);
        return start.clips.measure(positions(edit,TimelineClipSelection::selected(start.view)),axis);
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
