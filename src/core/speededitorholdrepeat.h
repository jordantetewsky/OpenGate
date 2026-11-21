// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturerouter.h"
#include <QElapsedTimer>
#include <functional>

namespace Unbound {
// Schedules repeat ticks after a recognized Hold. Owns no gesture threshold,
// command dispatch, native state or profile; stalls never create catch-up bursts.
class SpeedEditorHoldRepeat {
public:
    using Input=SpeedEditorGestureRouter::Input;
    using Clock=std::function<qint64()>;
    explicit SpeedEditorHoldRepeat(Clock clock={}):clock(std::move(clock)){elapsed.start();}
    void edge(const Input &input) {
        if(input.wheel || !input.pressed)cancel(input);
        else for(int i=entries.size()-1;i>=0;--i)
            if(same(entries[i].input,input) && entries[i].input.pressSequence!=input.pressSequence)entries.removeAt(i);
    }
    void start(const Input &input,int rate) {
        cancel(input);
        if(rate<1 || rate>60 || entries.size()>=64)return;
        const auto interval=qint64(1000000000LL/rate);
        entries.append({input,interval,now()+interval});
    }
    void cancel(const Input &input) {
        for(int i=entries.size()-1;i>=0;--i)if(same(entries[i].input,input))entries.removeAt(i);
    }
    void cancelDevice(quintptr device) {
        for(int i=entries.size()-1;i>=0;--i)if(entries[i].input.device==device)entries.removeAt(i);
    }
    QList<SpeedEditorGestureRouter::Gesture> take() {
        QList<SpeedEditorGestureRouter::Gesture> result;const auto time=now();
        for(auto &entry:entries)if(time>=entry.next) {
            result.append({entry.input,"hold",true});entry.next=time+entry.interval;
        }
        return result;
    }
    void clear(){entries.clear();}
    bool hasPending() const {return !entries.isEmpty();}
private:
    struct Entry {Input input;qint64 interval,next;};
    QList<Entry> entries;
    Clock clock;QElapsedTimer elapsed;
    qint64 now() const {return clock?clock():elapsed.nsecsElapsed();}
    static bool same(const Input &a,const Input &b){return a.token==b.token && a.device==b.device;}
};
}
