// SPDX-License-Identifier: MIT
#pragma once
#include <array>

namespace Unbound {
// Resolve 21.1.1 ARM64. The logical key is distinct from the selector.
struct SpeedEditorPhysicalKey {
    const char *key;
    int logicalKey,selector;
    int operation=0;
    bool silentRelease=false;
    // Some held operations emit their normal button-up after selector 306.
    bool pairedOperationRelease() const {
        return operation && (logicalKey==27 || logicalKey==34 || logicalKey==46 || logicalKey==47);
    }
};
inline constexpr std::array<SpeedEditorPhysicalKey,40> speedEditorPhysicalKeys{{
    {"smart_insrt",1,308},{"appnd",2,309},{"ripl_owr",3,310},
    {"close_up",4,311},{"place_on_top",5,312},{"src_owr",6,313},
    {"in",7,294},{"out",8,295},{"cut",15,314,0,true},{"dis",16,315,0,true},
    {"smth_cut",17,316,0,true},{"source",26,345},{"sync_bin",31,350},
    {"full_view",45,364},{"live_owr",48,367},{"esc",49,368},
    {"cam_1",51,370},{"cam_2",52,371},{"cam_3",53,372},
    {"cam_4",54,373},{"cam_5",55,374},{"cam_6",56,375},
    {"cam_7",57,376},{"cam_8",58,377},{"cam_9",59,378},
    // These keys start a held transaction. Its end uses selector 306 and
    // the original operation kind, with selector 307 for intervening turns.
    {"trim_in",9,296,1},{"trim_out",10,297,2},{"roll",11,298,3},
    {"slip_src",12,299,4},{"slip_dest",13,300,5},{"trans_dur",14,303,8},
    {"trans",34,353,15},{"snap",46,365,16},
    {"timeline",27,344,25},{"audio_level",44,362,13},{"split",47,366,19},
    // The ordinary Speed Editor release table emits no queue entry here.
    {"video_only",37,355,0,true},{"audio_only",38,356,0,true},
    {"ripl_del",43,361,0,true},{"stop_play",60,379,0,true}
}};
}
