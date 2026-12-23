// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <QJsonArray>
#include <QJsonObject>
#include "trackpadphysics.h"

namespace Unbound {
// Collect bounded contact and admission evidence per gesture. No coordinates,
// identifiers or per-frame logging are retained.
class TrackpadContactEvidence {
public:
    QJsonObject observe(const TrackpadPhysics::Sample &sample,double received) {
        if(!active && sample.fingers) {
            active=true;begin=sample.time;firstMulti=0;peak=rawPeak=previous=0;maxHandoff=0;routeTime=0;
            transitions=QJsonArray();axes=QJsonArray();lastAxis=-1;delivered=false;lastDirection=0;directionChanges=0;
        }
        if(!active)return {};
        peak=std::max(peak,sample.fingers);rawPeak=std::max(rawPeak,sample.rawContacts);
        maxHandoff=std::max(maxHandoff,1000*std::max(0.,received-sample.time));
        if(!firstMulti && sample.fingers>=3)firstMulti=sample.time;
        if(sample.fingers!=previous && transitions.size()<16) {
            transitions.append(QJsonObject{{"ms",1000*(sample.time-begin)},{"fingers",sample.fingers},{"raw",sample.rawContacts}});
        }
        previous=sample.fingers;
        if(sample.fingers)return {};
        active=false;
        if(peak<3 && rawPeak<3)return {};
        return {{"peak_fingers",peak},{"peak_raw_contacts",rawPeak},{"duration_ms",1000*(sample.time-begin)},
                {"first_route_ms",routeTime && firstMulti?1000*(routeTime-firstMulti):-1.},
                {"max_gui_handoff_ms",maxHandoff},{"contact_changes",transitions},{"axis_changes",axes}};
    }
    void routedAxis(TrackpadPhysics::Axis axis,double time) {
        const int value=int(axis);
        if(!active || !firstMulti || lastAxis==value)return;
        lastAxis=value;
        if(axes.size()<16)axes.append(QJsonObject{{"axis",axis==TrackpadPhysics::Axis::Circular?"circular":axis==TrackpadPhysics::Axis::Vertical?"vertical":"horizontal"},
            {"ms",1000*(time-firstMulti)}});
    }
    double admitted(double time) {
        routeTime=time;
        return firstMulti?1000*(time-firstMulti):-1.;
    }
    QJsonObject firstDelivery(double time,const QString &action,int delta) {
        if(!routeTime || !firstMulti || !delta)return {};
        const int direction=delta>0?1:-1;
        if(delivered) {
            if(direction==lastDirection)return {};
            lastDirection=direction;
            if(++directionChanges>32)return {};
            return {{"action",action},{"delta",delta},{"direction_change",directionChanges},
                    {"elapsed_ms",1000*(time-firstMulti)}};
        }
        delivered=true;lastDirection=direction;
        return {{"action",action},{"delta",delta},{"first_delivery_ms",1000*(time-firstMulti)},
                {"route_to_delivery_ms",1000*(time-routeTime)}};
    }
    void reset(){active=false;routeTime=0;delivered=false;}
private:
    QJsonArray transitions,axes;
    double begin=0,firstMulti=0,routeTime=0,maxHandoff=0;
    int peak=0,rawPeak=0,previous=0,lastDirection=0,directionChanges=0,lastAxis=-1;
    bool active=false,delivered=false;
};
}
