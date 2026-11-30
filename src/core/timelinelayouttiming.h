// SPDX-License-Identifier: MIT
#pragma once
#include <QElapsedTimer>
#include "diagnostics.h"
#include "latencystats.h"

namespace Unbound {
// Stage summaries driven by actual layout work. No timer, repaint request or
// per-move log; CPU layout costs must not be reported as display frame rate.
class TimelineLayoutTiming {
public:
    class Sample {
    public:
        explicit Sample(TimelineLayoutTiming &owner):owner(owner){timer.start();}
        void prepared(){preparation=timer.nsecsElapsed();}
        void nativeResized(){resize=timer.nsecsElapsed();}
        void mapped(){mapping=timer.nsecsElapsed();}
        ~Sample(){
            if(mapping<0)return;
            const auto total=timer.nsecsElapsed();
            owner.prepare.add(preparation);owner.nativeResize.add(resize-preparation);
            owner.remap.add(mapping-resize);owner.observe.add(total-mapping);owner.total.add(total);
            if(!owner.interval.isValid())owner.interval.start();
            else if(owner.interval.elapsed()>=5000)owner.flush();
        }
    private:
        TimelineLayoutTiming &owner;QElapsedTimer timer;
        qint64 preparation=0,resize=0,mapping=-1;
    };
    ~TimelineLayoutTiming(){flush();}
    void flush(){
        if(total.empty())return;
        logEvent("timeline.layout.timing",{{"prepare",prepare.summary()},{"native_resize",nativeResize.summary()},
            {"remap",remap.summary()},{"observe",observe.summary()},{"total",total.summary()},
            {"scope","CPU Timeline layout stages; not paint or GPU presentation"}});
        prepare.clear();nativeResize.clear();remap.clear();observe.clear();total.clear();interval.restart();
    }
private:
    LatencyStats prepare,nativeResize,remap,observe,total;QElapsedTimer interval;
};
}
