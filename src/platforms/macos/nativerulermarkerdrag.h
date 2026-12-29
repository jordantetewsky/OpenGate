// SPDX-License-Identifier: MIT
#pragma once
#include "nativerulermarkermove.h"
#include "nativerulerdragpaint.h"
#include "nativeeditcliptiming.h"
#include "nativeeditcapture.h"
#include "nativemarkerpanes.h"
#include "trackpadclipdragtarget.h"
#include "../../core/timelineclipdisplacement.h"
#include "../../core/rulerdraginput.h"
#include <algorithm>

namespace Unbound {
// A selected marker can also start the same native clip drag. Read the result
// after its release, so snapping, auto-scroll and rejected drops use Resolve's
// committed positions. Intermediate moves only update the visual offset.
class NativeRulerMarkerDrag : public QObject {
public:
    NativeRulerMarkerDrag(NativeMarkerPanes &panes,MarkerPaintStore &store)
        :panes(panes),store(store) {}
    std::function<void(const QString &,const RulerMarkerChanges &)> applied;
    std::function<void()> changed;
    void cancel() {
        paint.restore();
        held.reset();
        drag.reset();
        input=RulerDragInput{};
        duplicate=false;
    }
    bool active() const {return drag.has_value() || heldActive();}
    bool heldActive() const {return bool(held);}
    int project(MarkerPresentation &current,const QString &timeline,const MarkerFrameAxis &axis) {
        if(held && held->timeline==timeline && held->view) {
            const int offset=NativeRulerDragPaint::pixelOffset(axis,held->steps);
            if(offset) {
                paint.suppress(held->view->scene(),held->frames);
                NativeRulerDragPaint::project(current,held->frames,offset,false);
            } else paint.restore();
            return offset;
        }
        if(!drag || !input.preview() || timeline!=drag->timeline)return 0;
        NativeRulerDragPaint::project(current,drag->frames,input.preview(),duplicate);
        return duplicate?0:input.preview();
    }
    bool forwarding() const {return input.forwarding();}
    bool press(QGraphicsView *view,QWidget *receiver,QMouseEvent &event,bool fromMarker=false) {
        cancel();
        if(!view || !NativeEditTiming::active(view) ||
           (event.modifiers()!=Qt::NoModifier && event.modifiers()!=Qt::AltModifier))return false;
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
        drag=capture(view,clips);
        if(!drag)return false;
        duplicate=event.modifiers()==Qt::AltModifier;
        logEvent("marker-selection.drag-begin",{{"clips",clips.size()},{"markers",drag->frames.size()},{"ruler",fromMarker}});
        input.begin(receiver,event,fromMarker?std::optional<QPoint>(target.global):std::nullopt);
        return true;
    }
    NativeEditCapture heldMove(QGraphicsView *view) {
        if(!view || !NativeRulerMarkerMove::binding())return {};
        auto start=capture(view,TimelineClipSelection::selected(view));
        if(!start)return {};
        cancel();
        held=std::make_shared<Drag>(std::move(*start));
        const QPointer<NativeRulerMarkerDrag> owner(this);
        return {
            [owner,start=held]{
                const auto binding=NativeRulerMarkerMove::binding();
                if(!owner || !binding)return false;
                auto *stack=MacNativeHistory::verifiedStack(*binding);
                return stack && owner->complete(stack,*start,*binding);
            },
            [owner,start=held](int frames){
                if(!owner || owner->held!=start || !start->view)return;
                start->advance(frames);
                if(owner->changed)owner->changed();
            },
            [owner,start=held]{
                if(!owner || owner->held!=start)return;
                owner->cancel();
                if(owner->changed)owner->changed();
            }};
    }
    bool motion(QWidget *receiver,const QMouseEvent &event) {
        if(!drag || !input.owns(receiver))return false;
        const bool consumed=input.motion(receiver,event);
        if(!drag)return consumed;
        duplicate=event.modifiers().testFlag(Qt::AltModifier);
        if(duplicate || !input.preview())paint.restore();
        else if(drag->view)paint.suppress(drag->view->scene(),drag->frames);
        return consumed;
    }
    bool release(QWidget *receiver,QMouseEvent &event) {
        if(!drag || !input.owns(receiver))return false;
        const auto start=std::exchange(drag,{});
        paint.restore();
        const bool valid=!event.modifiers().testFlag(Qt::AltModifier) && start->view &&
                         input.moved(event) && start->timeline==MacNativeMarkerIdentity::timeline();
        const auto binding=valid?NativeRulerMarkerMove::binding():std::nullopt;
        if(!binding) {
            input.release(event);
            return true;
        }
        MacNativeHistory::HistoryCompound compound(*binding);
        if(!compound.begin("OpenGateMoveClipsAndMarkers","Move Clips and Markers")) {
            input.release(event);
            return true;
        }
        // Deliver the original release once inside the compound. Clear the
        // pending drag before dispatch so the nested event cannot open it again.
        input.release(event);
        const auto delta=displacement(*start);
        const bool applied=delta && complete(compound.nativeStack(),*start,*binding,*delta);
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
        QString timeline;
        QSet<qint64> frames;
        QVector<MacClipColor::Target> targets;
        TimelineClipDisplacement clips;
        QSet<qint64> ruler;
        qint64 initialFrame=0;
        qint64 steps=0;
        bool observed=false;
        void advance(int delta) {
            // Resolve may defer the model update until release. Until the
            // first visible change, use the accepted native frame increments.
            // Once the clip moves, follow its actual position through snaps.
            const auto span=NativeEditClipTiming::read(targets.first());
            if(span && (observed || span->start.frame!=initialFrame)) {
                observed=true;
                steps=span->start.frame-initialFrame;
            } else if(!observed)steps+=delta;
        }
    };
    NativeMarkerPanes &panes;
    MarkerPaintStore &store;
    std::optional<Drag> drag;
    std::shared_ptr<Drag> held;
    RulerDragInput input;
    NativeRulerDragPaint paint;
    bool duplicate=false;
    template<class Clips> std::optional<Drag> capture(QGraphicsView *view,const Clips &clips) {
        const auto timeline=MacNativeMarkerIdentity::timeline();
        auto *pane=panes.find(timeline);
        if(!pane || pane->view!=view || pane->scene!=view->scene() || !NativeEditTiming::playhead(view))return {};
        const auto &selection=pane->selection;
        if(selection.selected().isEmpty())return {};
        QVector<MacClipColor::Target> targets;
        for(const auto &clip:clips) {
            auto target=MacClipColor::Target::capture(clip.object);
            if(!target)break;
            targets.append(*target);
        }
        const auto before=positions(targets);
        if(timeline.isEmpty() || before.size()!=clips.size()) {
            logEvent("marker-selection.drag-unavailable",{{"clips",clips.size()},{"positions",before.size()}});
            return {};
        }
        const auto ruler=NativeEditMarkerText{}.rulerFrames();
        if(!ruler || !ruler->contains(selection.selected()))return {};
        const auto initialFrame=before.value(targets.first().id).start;
        return Drag{view,timeline,selection.selected(),std::move(targets),TimelineClipDisplacement(before),
                    *ruler,initialFrame};
    }
    static TimelineClipDisplacement::Positions positions(const QVector<MacClipColor::Target> &targets) {
        TimelineClipDisplacement::Positions result;
        for(const auto &target:targets) {
            const auto span=NativeEditClipTiming::read(target);
            if(!span || target.id.isEmpty() || result.contains(target.id))return {};
            result.insert(target.id,{span->start.frame,span->duration.frame,span->start.fraction,span->duration.fraction});
        }
        return result;
    }
    static std::optional<qint64> displacement(const Drag &start) {
        if(!start.view || !NativeEditTiming::active(start.view) ||
           start.timeline!=MacNativeMarkerIdentity::timeline())return {};
        return start.clips.measure(positions(start.targets));
    }
    bool complete(void *stack,const Drag &start,const MacNativeHistory::Binding &binding,
                  std::optional<qint64> measured={}) {
        const auto delta=measured?measured:displacement(start);
        if(!delta || !stack)return false;
        if(!*delta)return true;
        const auto after=NativeEditMarkerText{}.rulerFrames();
        if(!after)return false;
        using Drop=RulerMarkerSelection::Drop;
        const auto drop=RulerMarkerSelection::drop(start.ruler,*after,start.frames,*delta);
        if(drop==Drop::Rejected)return false;
        if(drop==Drop::Move && !NativeRulerMarkerMove::move(start.timeline,start.frames,*delta))return false;
        return submit(stack,start,*delta,binding);
    }
    bool submit(void *stack,const Drag &start,qint64 delta,
                const MacNativeHistory::Binding &binding) {
        const auto applied=std::make_shared<bool>(false);
        MacNativeHistory::HistoryAction action(binding);
        auto swap=[owner=QPointer<NativeRulerMarkerDrag>(this),timeline=start.timeline,
                   frames=start.frames,delta,applied](MacNativeHistory::UiActUpdates &) mutable noexcept {
            try {
                if(!owner || !owner->store.relocateRuler(timeline,frames,delta))return;
                RulerMarkerChanges change;
                QSet<qint64> next;
                for(auto frame:frames) {
                    change.moves.insert(frame,frame+delta);
                    next.insert(frame+delta);
                }
                if(owner->applied)owner->applied(timeline,change);
                frames=std::move(next);
                delta=-delta;
                *applied=true;
            } catch(...) {}
        };
        return action.create("OpenGateMoveMarkerPaint","Move Marker Colors",swap) &&
               action.submit(stack) && *applied;
    }
};
}
