// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>

namespace Unbound {
enum class ClipMoveFollow { Smooth, PageJump, Off };
// Correction in native viewport pixels. A selection wider than the viewport
// follows its leading edge in the direction of movement.
inline int timelineClipFollowOffset(int left,int right,int width,int direction,ClipMoveFollow mode=ClipMoveFollow::Smooth) {
    if(width<=0 || !direction || right<left || mode==ClipMoveFollow::Off)return 0;
    const int margin=std::min(48,std::max(8,width/12));
    const int trailing=std::max(margin,width-margin);
    int correction=0;
    if(direction>0) {
        if(right>trailing)correction=right-trailing;
        else if(right<margin)correction=right-margin;
    } else {
        if(left<margin)correction=left-margin;
        else if(left>trailing)correction=left-trailing;
    }
    if(mode==ClipMoveFollow::PageJump) {
        if(correction*direction<=0)return 0;
        const int page=std::max(1,trailing-margin);
        correction=correction>0?std::max(correction,page):std::min(correction,-page);
    }
    return correction;
}
}
