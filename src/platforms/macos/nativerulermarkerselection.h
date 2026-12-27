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
    bool press(const QMouseEvent &event,const std::optional<MarkerProjection> &hit) {
        if(!selection.active(MacNativeMarkerIdentity::timeline()))return false;
        if(event.modifiers()==Qt::ShiftModifier && hit && selection.toggle(hit->anchor)) {
            changed();
            return true;
        }
        if(hit && hit->anchor.clip.isEmpty())clear();
        else QTimer::singleShot(0,this,[this]{
            if(!view || TimelineClipSelection::selected(view).isEmpty())clear();
        });
        return false;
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
        if(!cursor || !text.available())return clear();
        QSet<qint64> frames;
        for(const auto &marker:text.rulerMarkers())frames.insert(marker.frame);
        selection.select(timeline,side,*cursor,frames);
        changed();
    }
};
}
