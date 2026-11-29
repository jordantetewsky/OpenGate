// SPDX-License-Identifier: MIT
#pragma once

namespace Unbound {
// Recognition choices for one effective physical episode. Native timing remains
// in the platform detector; this value owns neither clocks nor input state.
struct SpeedEditorGesturePolicy {
    bool paired=false;
    int flags=1;
    bool deferSingle=true;
    bool refreshWhenIdle=false;
    bool nativeFamily=false;
    SpeedEditorGesturePolicy()=default;
    // Compatibility for ports which only distinguish native flags 1 and 3.
    SpeedEditorGesturePolicy(bool doubles):paired(true),flags(doubles?3:1) {}
    SpeedEditorGesturePolicy(bool paired,int flags,bool deferSingle=true,bool refreshWhenIdle=false)
        :paired(paired),flags(flags),deferSingle(deferSingle),refreshWhenIdle(refreshWhenIdle) {}
    operator bool() const {return flags!=1;}
    bool valid() const {return flags==1 || (paired && (flags==3 || flags==7));}
    bool operator==(const SpeedEditorGesturePolicy &other) const {
        return paired==other.paired && flags==other.flags && deferSingle==other.deferSingle && refreshWhenIdle==other.refreshWhenIdle && nativeFamily==other.nativeFamily;
    }
    bool operator!=(const SpeedEditorGesturePolicy &other) const {return !(*this==other);}
};
}
