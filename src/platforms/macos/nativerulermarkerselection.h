// SPDX-License-Identifier: MIT
#pragma once
#include "nativemarkerpanes.h"
#include "../../core/nativecommandactivity.h"
#include <QMouseEvent>

namespace Unbound {
class NativeRulerMarkerSelection : public QObject {
public:
    using Changed=std::function<void()>;
    using Pane=NativeMarkerPanes::Pane;
    struct Cursor {
        qint64 frame;
        QSet<qint64> ruler;
    };
    using ActivePane=std::function<Pane *()>;
    using ReadCursor=std::function<std::optional<Cursor>(const Pane &)>;
    NativeRulerMarkerSelection(NativeMarkerPanes &panes,Changed changed,
                               ActivePane active={},ReadCursor cursor=readCursor)
        :panes(panes),changed(std::move(changed)),resolve(std::move(active)),cursor(std::move(cursor)) {
        if(auto *activity=NativeCommandActivity::shared())
            token=activity->subscribe(this,[this](const QString &sources){
                const auto side=RulerMarkerSelection::direction(sources);
                if(!side && !sources.contains("editDeselectAll") && !sources.contains("editSelectAll"))return;
                auto *pane=activePane();
                if(!pane)return;
                if(side) {
                    const auto *display=ColorDisplaySettings::shared();
                    if(!display || !display->rulerMarkersInAllTracks())return;
                    const auto snapshot=this->cursor(*pane);
                    if(activePane()!=pane)return;
                    if(!snapshot) {
                        pane->selection.clear();
                        this->changed();
                        return;
                    }
                    pane->selection.select(pane->timeline,*side,snapshot->frame,snapshot->ruler);
                    logEvent("marker-selection.changed",{{"forward",*side==RulerMarkerSelection::Direction::Forward},
                             {"cursor",double(snapshot->frame)},{"ruler",snapshot->ruler.size()},
                             {"selected",pane->selection.selected().size()}});
                }
                else pane->selection.clear();
                this->changed();
            });
    }
    ~NativeRulerMarkerSelection() override {
        if(auto *activity=NativeCommandActivity::existing())activity->unsubscribe(token);
    }
    void clear() {
        band.reset();
        panes.clearSelections();
    }
    bool press(const QMouseEvent &event,const std::optional<MarkerProjection> &hit,const MarkerPresentation &current) {
        band.reset();
        const auto *display=ColorDisplaySettings::shared();
        if(!display || !display->rulerMarkersInAllTracks())return false;
        auto *pane=activePane();
        if(!pane || (hit && hit->anchor.timeline!=pane->timeline))return false;
        auto &selection=pane->selection;
        auto *view=pane->view.data();
        const NativeEditMarkerProjection edit(view);
        const auto at=event.pos();
        const bool inTracks=current.tracks.contains(at);
        const bool inRuler=at.x()>=current.tracks.left() && at.x()<=current.tracks.right() &&
                           at.y()>=0 && at.y()<current.tracks.top();
        if((inTracks || inRuler) && !hit && !current.clips.contains(at) &&
           (event.modifiers()==Qt::NoModifier || event.modifiers()==Qt::ShiftModifier)) {
            const bool extend=event.modifiers()==Qt::ShiftModifier;
            band=Band{edit.surface(),pane->timeline,at,extend?selection.selected():QSet<qint64>{}};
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
private:
    struct Band {QPointer<QWidget> surface;QString timeline;QPoint point;QSet<qint64> initial;bool started=false;};
    void updateBand(QPoint at,MarkerPaintLayer &layer) {
        if(!band->started && (at-band->point).manhattanLength()<QApplication::startDragDistance())return;
        band->started=true;
        const auto &current=layer.current();
        if(current.markers.isEmpty())return;
        const auto &timeline=current.markers.first().anchor.timeline;
        if(timeline.isEmpty())return;
        auto *pane=activePane();
        if(!pane || pane->timeline!=band->timeline || timeline!=pane->timeline || pane->layer!=&layer)return;
        auto &selection=pane->selection;
        if(selection.preview(timeline,current,QRect(band->point,at).normalized(),band->initial))
            layer.selectRuler(timeline,selection.selected());
    }
    std::optional<Band> band;
    NativeMarkerPanes &panes;
    Changed changed;
    ActivePane resolve;
    ReadCursor cursor;
    quint64 token=0;
    Pane *activePane() const {
        if(resolve)return resolve();
        auto *pane=panes.find(MacNativeMarkerIdentity::timeline());
        if(!pane || !pane->view || !pane->layer || pane->scene!=pane->view->scene() ||
           !NativeEditTiming::active(pane->view) || currentWorkspacePage(resolveMainWindow())!="edit")return nullptr;
        return pane;
    }
    static std::optional<Cursor> readCursor(const Pane &pane) {
        NativeEditMarkerText text(NativeEditTiming::sequence(pane.view));
        const auto cursor=NativeEditTiming::playhead(pane.view);
        const char *reason=nullptr;
        const auto frames=text.rulerFrames(&reason);
        if(!cursor || !frames) {
            logEvent("marker-selection.unavailable",{{"cursor",bool(cursor)},{"ruler",bool(frames)},
                     {"reason",reason?QString::fromLatin1(reason):QStringLiteral("missing-playhead")}});
            return {};
        }
        return Cursor{*cursor,*frames};
    }
};
}
