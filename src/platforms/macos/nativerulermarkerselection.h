// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkerprojection.h"
#include "nativeedittiming.h"
#include "../../core/rulermarkerselection.h"
#include "../../core/nativecommandactivity.h"
#include <QMouseEvent>

namespace Unbound {
class NativeRulerMarkerSelection : public QObject {
public:
    using Changed=std::function<void()>;
    NativeRulerMarkerSelection(const QPointer<QGraphicsView> &view,Changed changed)
        :view(view),changed(std::move(changed)) {
        if(auto *activity=NativeCommandActivity::shared())
            token=activity->subscribe(this,[this](const QString &sources){
                const auto side=RulerMarkerSelection::direction(sources);
                if(side)select(*side);
                else if(sources.contains("editDeselectAll") || sources.contains("editSelectAll"))clear();
            });
    }
    ~NativeRulerMarkerSelection() override {
        if(auto *activity=NativeCommandActivity::existing())activity->unsubscribe(token);
    }
    void clear() {
        band.reset();
        if(selection.selected().isEmpty()){selection.clear();return;}
        selection.clear();
        changed();
    }
    void project(MarkerPresentation &current,const QString &timeline) {
        if(!selection.active(timeline)){selection.clear();return;}
        for(auto &marker:current.markers)marker.selected=selection.contains(marker.paintSource.value_or(marker.anchor));
    }
    bool press(const QMouseEvent &event,const std::optional<MarkerProjection> &hit,const MarkerPresentation &current) {
        band.reset();
        const auto *display=ColorDisplaySettings::shared();
        if(!display || !display->rulerMarkersInAllTracks())return false;
        if(!view)return false;
        if(hit && hit->anchor.timeline!=MacNativeMarkerIdentity::timeline())return false;
        const NativeEditMarkerProjection edit(view);
        const auto at=event.pos();
        const bool inTracks=current.tracks.contains(at);
        const bool inRuler=at.x()>=current.tracks.left() && at.x()<=current.tracks.right() &&
                           at.y()>=0 && at.y()<current.tracks.top();
        if((inTracks || inRuler) && !hit && !current.clips.contains(at) &&
           (event.modifiers()==Qt::NoModifier || event.modifiers()==Qt::ShiftModifier)) {
            const bool extend=event.modifiers()==Qt::ShiftModifier;
            band=Band{edit.surface(),at,extend?selection.selected():QSet<qint64>{}};
        }
        bool selectedClip=false;
        if(inTracks && event.modifiers()==Qt::NoModifier && !selection.selected().isEmpty())
            for(const auto &clip:TimelineClipSelection::selected(view))
                if(clip.object && edit.clipBounds(clip).contains(at))selectedClip=true;
        const auto result=selection.press(hit?&hit->anchor:nullptr,event.modifiers(),inTracks,selectedClip);
        if(result!=RulerMarkerSelection::Click::Unchanged)changed();
        return result==RulerMarkerSelection::Click::Consumed;
    }
    void motion(QWidget *receiver,const QMouseEvent &event,MarkerPaintLayer &layer) {
        if(!band || receiver!=band->surface || !(event.buttons()&Qt::LeftButton))return;
        updateBand(event.pos(),layer);
    }
    bool release(QWidget *receiver,const QMouseEvent &event,MarkerPaintLayer &layer) {
        if(!band || receiver!=band->surface || event.button()!=Qt::LeftButton)return false;
        updateBand(event.pos(),layer);
        band.reset();
        return true;
    }
    bool contains(const MarkerAnchor &anchor) const {return selection.contains(anchor);}
    const QSet<qint64> &selected() const {return selection.selected();}
    void rebind(const QString &timeline,const RulerMarkerChanges &change) {
        selection.rebind(timeline,change);
    }
    void relocate(const QString &timeline,const QSet<qint64> &frames,qint64 delta) {
        if(selection.active(timeline)) {
            selection.relocate(timeline,frames,delta);
            changed();
        }
    }
private:
    struct Band {QPointer<QWidget> surface;QPoint point;QSet<qint64> initial;bool started=false;};
    void updateBand(QPoint at,MarkerPaintLayer &layer) {
        if(!band->started && (at-band->point).manhattanLength()<QApplication::startDragDistance())return;
        band->started=true;
        const auto &current=layer.current();
        if(current.markers.isEmpty())return;
        const auto &timeline=current.markers.first().anchor.timeline;
        if(timeline.isEmpty())return;
        if(selection.preview(timeline,current,QRect(band->point,at).normalized(),band->initial))
            layer.selectRuler(timeline,selection.selected());
    }
    std::optional<Band> band;
    const QPointer<QGraphicsView> &view;
    Changed changed;
    quint64 token=0;
    RulerMarkerSelection selection;
    void select(RulerMarkerSelection::Direction side) {
        const auto *display=ColorDisplaySettings::shared();
        if(!display || !display->rulerMarkersInAllTracks() || !view || !view->isVisible() ||
           !view->scene() || currentWorkspacePage(resolveMainWindow())!="edit")return clear();
        const auto timeline=MacNativeMarkerIdentity::timeline();
        if(timeline.isEmpty())return clear();
        NativeEditMarkerText text;
        const auto cursor=NativeEditTiming::playhead(view);
        const auto frames=text.rulerFrames();
        if(!cursor || !frames) {
            logEvent("marker-selection.unavailable",{{"cursor",bool(cursor)},{"ruler",bool(frames)}});
            return clear();
        }
        selection.select(timeline,side,*cursor,*frames);
        logEvent("marker-selection.changed",{{"forward",side==RulerMarkerSelection::Direction::Forward},
                 {"cursor",double(*cursor)},{"ruler",frames->size()},{"selected",selection.selected().size()}});
        changed();
    }
};
}
