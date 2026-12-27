// SPDX-License-Identifier: MIT
#pragma once
#include "nativeeditmarkerprojection.h"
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
        if(selection.selected().isEmpty()){selection.clear();return;}
        selection.clear();
        changed();
    }
    void project(MarkerPresentation &current,const QString &timeline) {
        if(!selection.active(timeline)){selection.clear();return;}
        for(auto &marker:current.markers)marker.selected=selection.contains(marker.anchor);
    }
    bool press(const QMouseEvent &event,const std::optional<MarkerProjection> &hit,const QRect &tracks) {
        const auto *display=ColorDisplaySettings::shared();
        if(!display || !display->rulerMarkersInAllTracks())return false;
        if(!view || (selection.selected().isEmpty() && !hit))return false;
        if(hit && hit->anchor.timeline!=MacNativeMarkerIdentity::timeline())return false;
        const NativeEditMarkerProjection edit(view);
        const auto at=edit.surface()->mapFromGlobal(event.globalPos());
        const bool inTracks=tracks.contains(at);
        bool selectedClip=false;
        if(inTracks && event.modifiers()==Qt::NoModifier && !selection.selected().isEmpty())
            for(const auto &clip:TimelineClipSelection::selected(view))
                if(clip.object && edit.clipBounds(clip).contains(at))selectedClip=true;
        const auto result=selection.press(hit?&hit->anchor:nullptr,event.modifiers(),inTracks,selectedClip);
        if(result!=RulerMarkerSelection::Click::Unchanged)changed();
        return result==RulerMarkerSelection::Click::Consumed;
    }
    const QSet<qint64> &selected() const {return selection.selected();}
    void relocate(const QString &timeline,const QSet<qint64> &frames,qint64 delta) {
        if(selection.active(timeline)) {
            selection.relocate(timeline,frames,delta);
            changed();
        }
    }
private:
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
        const auto cursor=NativeEditMarkerProjection(view).rulerCursor(timeline);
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
