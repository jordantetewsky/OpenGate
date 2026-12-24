// SPDX-License-Identifier: MIT
#pragma once
#include <QEvent>
#include <QElapsedTimer>
#include <QLayout>
#include <QPointer>
#include <QTimer>
#include "diagnostics.h"
#include "timelinecontentinspection.h"
namespace Unbound {
// Temporary read-only transition evidence. Does not own presentation or input.
class TimelinePresentationProbe : public QObject {
public:
    explicit TimelinePresentationProbe(QObject *owner,
        bool enabled=qEnvironmentVariableIntValue("OPENGATE_TIMELINE_PRESENTATION_PROBE")==1)
        :QObject(owner),enabled(enabled) {}
    void observe(QWidget *widget,QEvent::Type type) {
        if(!enabled)return;
        if(type!=QEvent::Show && type!=QEvent::Hide && type!=QEvent::ParentChange &&
           type!=QEvent::Resize && type!=QEvent::LayoutRequest)return;
        if(!widget || !relevant(widget->objectName()))return;
        // Resize traffic must not exhaust evidence for a Hide/Show/reparent
        // hours later. Geometry detail is capped; structural events remain
        // event-driven and use the existing rotating diagnostic log.
        if(type==QEvent::Resize || type==QEvent::LayoutRequest) {
            if(geometryCaptures>=256 || (geometryClock.isValid() && geometryClock.elapsed()<100))return;
            geometryClock.restart();++geometryCaptures;
        }
        const bool inspect=widget->objectName()=="frameConformTimelines" &&
            widget->isVisible() && type!=QEvent::Resize && type!=QEvent::LayoutRequest && contentCaptures<8;
        if(inspect)++contentCaptures;
        const auto before=snapshot(widget,inspect);
        const auto sequence=++captures;
        logEvent("timeline.presentation.transition",{{"sequence",sequence},{"event_type",int(type)},
            {"phase","before-handler"},{"state",before},{"read_only",true}});
        QPointer<QWidget> alive=widget;
        QTimer::singleShot(0,this,[alive,sequence,inspect] {
            logEvent("timeline.presentation.transition",{{"sequence",sequence},{"phase","next-turn"},
                {"state",alive?snapshot(alive,inspect):QJsonObject{{"destroyed",true}}},{"read_only",true}});
        });
    }
private:
    const bool enabled;
    int captures=0,geometryCaptures=0,contentCaptures=0;
    QElapsedTimer geometryClock;
    static bool relevant(const QString &name) {
        return name=="frameEditToolbarTop" || name=="frameConformTimelines" ||
            name=="timelineTabsHolder" || name=="frameEditTimelineAndAudioView" ||
            name=="unboundNativePanelPosition_frameEditToolbarTop" ||
            name=="unboundPanelOverflow_frameEditToolbarTop";
    }
    static QJsonObject snapshot(QWidget *widget,bool inspect=false) {
        QJsonArray ancestry,children;
        for(auto p=widget;p && ancestry.size()<12;p=p->parentWidget()) {
            auto state=widgetState(p,false);
            state["maximum_height"]=p->maximumHeight();
            state["layout_class"]=p->layout()?p->layout()->metaObject()->className():"";
            state["layout_index"]=p->parentWidget() && p->parentWidget()->layout()?
                p->parentWidget()->layout()->indexOf(p):-1;
            ancestry.append(state);
        }
        for(auto child:widget->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly)) {
            if(children.size()>=24)break;
            children.append(widgetState(child,false));
        }
        QJsonObject result{{"ancestry",ancestry},{"children",children}};
        if(inspect)result["content"]=TimelineContentInspection::capture(widget);
        return result;
    }
};
}
