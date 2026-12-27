// SPDX-License-Identifier: MIT
#pragma once
#include "nativerulermarkermove.h"
#include "nativerulermarkerselection.h"
#include "nativemarkerboxes.h"
#include "../../core/timelineclipdisplacement.h"
#include <algorithm>

namespace Unbound {
// Only a selected clip body can start a mixed drag. Read the native result
// after its release, so snapping, auto-scroll and rejected drops use Resolve's
// committed positions. Nothing runs on intermediate mouse moves.
class NativeRulerMarkerDrag : public QObject {
public:
    NativeRulerMarkerDrag(NativeRulerMarkerSelection &selection,MarkerPaintStore &store,NativeMarkerBoxes &boxes)
        :selection(selection),store(store),boxes(boxes) {}
    void cancel() {drag.reset();}
    void press(QGraphicsView *view,QWidget *receiver,const QMouseEvent &event) {
        cancel();
        if(!view || selection.selected().isEmpty() || event.modifiers()!=Qt::NoModifier ||
           !NativeRulerMarkerMove::binding())return;
        NativeEditMarkerProjection edit(view);
        const auto point=edit.surface()->mapFromGlobal(event.globalPos());
        const auto clips=TimelineClipSelection::selected(view);
        bool inside=false;
        for(const auto &clip:clips) {
            const auto bounds=edit.clipBounds(clip);
            if(bounds.adjusted(5,0,-5,0).contains(point))inside=true;
        }
        if(!inside)return;
        const auto timeline=MacNativeMarkerIdentity::timeline();
        MarkerFrameAxis axis;
        edit.collect(timeline,&axis);
        TimelineClipDisplacement start(positions(edit,clips),axis);
        if(start.valid())drag=Drag{view,receiver,event.globalPos(),timeline,selection.selected(),std::move(start)};
        else logEvent("marker-selection.drag-unavailable",{{"clips",clips.size()},{"scale",axis.step}});
    }
    bool release(QWidget *receiver,QMouseEvent &event) {
        if(!drag || receiver!=drag->receiver)return false;
        const auto start=std::exchange(drag,{});
        if(!start->view || (event.globalPos()-start->press).manhattanLength()<QApplication::startDragDistance() ||
           start->frames!=selection.selected() || start->timeline!=MacNativeMarkerIdentity::timeline())return false;
        const auto binding=NativeRulerMarkerMove::binding();
        if(!binding)return false;
        MacNativeHistory::HistoryCompound compound(*binding);
        if(!compound.begin("OpenGateMoveClipsAndMarkers","Move Clips and Markers"))return false;
        // Deliver the original release once inside the compound. Clear the
        // pending drag before dispatch so the nested event cannot open it again.
        QApplication::sendEvent(receiver,&event);
        const auto delta=displacement(*start);
        const bool moved=delta && *delta;
        const bool applied=!moved || (NativeRulerMarkerMove::move(start->timeline,start->frames,*delta) &&
                                      submit(compound,*start,*delta,*binding));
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
    };
    NativeRulerMarkerSelection &selection;
    MarkerPaintStore &store;
    NativeMarkerBoxes &boxes;
    std::optional<Drag> drag;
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
