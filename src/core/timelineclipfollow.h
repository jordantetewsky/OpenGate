// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>

namespace Unbound {
// Correction in native viewport pixels. A selection wider than the viewport
// follows its leading edge in the direction of movement.
inline int timelineClipFollowOffset(int left,int right,int width,int direction) {
    if(width<=0 || !direction || right<left)return 0;
    const int margin=std::min(48,std::max(8,width/12));
    const int trailing=std::max(margin,width-margin);
    if(direction>0) {
        if(right>trailing)return right-trailing;
        if(right<margin)return right-margin;
    } else {
        if(left<margin)return left-margin;
        if(left>trailing)return left-trailing;
    }
    return 0;
}
}
