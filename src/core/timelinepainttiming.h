// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include "diagnostics.h"
#include "latencystats.h"
namespace Unbound {
// Bounded CPU paint summaries. No per-frame logging, scene discovery, extra
// repaint requests or polling timer; the existing paint drives collection.
class TimelinePaintTiming {
public:
    explicit TimelinePaintTiming(QString surface = {}) : surface(std::move(surface)) {}
    class Sample {
    public:
        explicit Sample(TimelinePaintTiming &owner):owner(owner){timer.start();}
        void sceneRendered(){scene=timer.nsecsElapsed();}
        ~Sample(){
            if(scene<0)return;
            const auto total=timer.nsecsElapsed();
            owner.scene.add(scene);owner.composite.add(total-scene);owner.total.add(total);
            if(!owner.interval.isValid())owner.interval.start();
            else if(owner.interval.elapsed()>=5000)owner.flush();
        }
    private:
        TimelinePaintTiming &owner;QElapsedTimer timer;qint64 scene=-1;
    };
    ~TimelinePaintTiming(){flush();}
    void flush(){
        if(total.empty())return;
        QJsonObject event{{"scene_render",scene.summary()},
            {"composition",composite.summary()},{"total",total.summary()},
            {"scope","CPU native scene rendering and overlay composition; not GPU presentation"}};
        if (!surface.isEmpty()) event["surface"]=surface;
        logEvent("timeline.paint.timing",event);
        scene.clear();composite.clear();total.clear();interval.restart();
    }
private:
    QString surface;
    LatencyStats scene,composite,total;QElapsedTimer interval;
};
}
