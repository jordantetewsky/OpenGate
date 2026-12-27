// SPDX-License-Identifier: MIT
#pragma once
#include <array>

namespace Unbound {
// Resolve 21.1.1 ARM64. Both switch tables reach the ordinary paired queue
// calls for these controls. The logical key is distinct from the selector.
struct SpeedEditorPhysicalKey {
    const char *key;
    int logicalKey,selector;
    int operation=0;
};
inline constexpr std::array<SpeedEditorPhysicalKey,31> speedEditorPhysicalKeys{{
    {"smart_insrt",1,308},{"appnd",2,309},{"ripl_owr",3,310},
    {"close_up",4,311},{"place_on_top",5,312},{"src_owr",6,313},
    {"in",7,294},{"out",8,295},{"cut",15,314},{"dis",16,315},
    {"smth_cut",17,316},{"source",26,345},{"sync_bin",31,350},
    {"full_view",45,364},{"live_owr",48,367},{"esc",49,368},
    {"cam_1",51,370},{"cam_2",52,371},{"cam_3",53,372},
    {"cam_4",54,373},{"cam_5",55,374},{"cam_6",56,375},
    {"cam_7",57,376},{"cam_8",58,377},{"cam_9",59,378},
    // These keys start a held transaction. Its end uses selector 306 and
    // the original operation kind, with selector 307 for intervening turns.
    {"trim_in",9,296,1},{"trim_out",10,297,2},{"roll",11,298,3},
    {"slip_src",12,299,4},{"slip_dest",13,300,5},{"trans_dur",14,303,8}
}};
}
