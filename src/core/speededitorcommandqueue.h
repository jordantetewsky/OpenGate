// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorgesturerouter.h"

namespace Unbound {
// Bounds deferred command delivery so wheel motion cannot monopolize one GUI
// timer callback. Profile/context cancellation is requested by the coordinator.
class SpeedEditorCommandQueue {
public:
    using Gesture=SpeedEditorGestureRouter::Gesture;
    struct Entry {Gesture gesture;bool execute=true;};
    bool append(const Gesture &gesture,int repetitions=1,bool execute=true) {
        if(!problem.isEmpty())return false;
        if(repetitions<0 || repetitions>capacity-pending.size()) {
            problem="command-delivery-capacity-exceeded";pending.clear();return false;
        }
        for(int i=0;i<repetitions;++i)pending.append({gesture,execute});
        return true;
    }
    QList<Entry> take() {
        QList<Entry> result;
        for(int i=0;i<perTurn && !pending.isEmpty();++i)result.append(pending.takeFirst());
        return result;
    }
    bool defer(const QList<Entry> &batch,int first) {
        if(first<0 || first>batch.size() || batch.size()-first>capacity-pending.size()) {
            problem="command-delivery-capacity-exceeded";pending.clear();return false;
        }
        for(int i=batch.size()-1;i>=first;--i)pending.prepend(batch[i]);
        return true;
    }
    bool hasPending() const {return !pending.isEmpty();}
    void cancelRepeats(quintptr device) {
        for(int i=pending.size()-1;i>=0;--i)
            if(pending[i].gesture.repeated && pending[i].gesture.input.device==device)pending.removeAt(i);
    }
    QString failure() const {return problem;}
    void clear() {pending.clear();problem.clear();}
private:
    static constexpr int capacity=1024,perTurn=16;
    QList<Entry> pending;
    QString problem;
};
}
