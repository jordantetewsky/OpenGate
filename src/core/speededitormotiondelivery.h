// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordialcommands.h"
#include "latencystats.h"
#include "diagnostics.h"
#include <QElapsedTimer>

namespace Unbound {
// Combine only compatible turns already in this GUI cycle. No extra delay,
// timer or carry across releases, changes of direction or modifier edges.
class SpeedEditorMotionDelivery {
public:
    template<class Request>
    static int combine(const QList<Request> &ready,int &at,const QString &command,Request &first) {
        if(first.value!=2 || !first.steps || (!SpeedEditorDialCommands::edit(command) &&
           !command.startsWith("horizontal-drag-") && !SpeedEditorDialCommands::zoom(command)))return 1;
        const int start=at;
        while(at+1<ready.size()) {
            const auto &next=ready.at(at+1);
            if(next.value!=2 || next.token!=first.token || next.logicalKey!=first.logicalKey ||
               next.device!=first.device || next.epoch!=first.epoch || next.mode!=first.mode ||
               !next.steps || (next.steps<0)!=(first.steps<0))break;
            const auto combined=qint64(first.steps)+next.steps;
            // Leave headroom for Fast mode before the native 120-step limit.
            if(qAbs(combined)>60)break;
            first.steps=int(combined);
            ++at;
        }
        return at-start+1;
    }

    void record(const QString &command,bool finish,int reports,double age,qint64 duration) {
        if(!interval.isValid())interval.start();
        if(!finish) {
            cost.add(duration);
            if(age>=0 && age<60)queue.add(qint64(age*1.e9));
            turns+=reports;
        }
        if((finish || interval.elapsed()>=5000) && !cost.empty()) {
            logEvent("speed-editor.motion.timing",{{"command",command},{"reports",turns},
                {"queue_to_dispatch",queue.summary()},{"gui_delivery",cost.summary()}});
            cost.clear();
            queue.clear();
            turns=0;
            interval.invalidate();
        }
    }
private:
    QElapsedTimer interval;
    LatencyStats cost,queue;
    int turns=0;
};
}
