// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>

namespace Unbound::SpeedEditorPhysicalKeys {
// Stable physical HID identities, independent of the assigned command.
// Evidence: build/speed-editor-mapping-audit-20261114/physical-label-map-43.json.
struct Key {std::uint16_t rawKey;const char *key;};
inline constexpr std::array<Key,43> inventory{{
    {1,"smart_insrt"},{2,"appnd"},{3,"ripl_owr"},{4,"close_up"},
    {5,"place_on_top"},{6,"src_owr"},{7,"in"},{8,"out"},
    {9,"trim_in"},{10,"trim_out"},{11,"roll"},{12,"slip_src"},
    {13,"slip_dest"},{14,"trans_dur"},{15,"cut"},{16,"dis"},
    {17,"smth_cut"},{26,"source"},{27,"timeline"},{28,"shtl"},
    {29,"jog"},{30,"scrl"},{31,"sync_bin"},{34,"trans"},
    {37,"video_only"},{38,"audio_only"},{43,"ripl_del"},{44,"audio_level"},
    {45,"full_view"},{46,"snap"},{47,"split"},{48,"live_owr"},
    {49,"esc"},{51,"cam_1"},{52,"cam_2"},{53,"cam_3"},{54,"cam_4"},
    {55,"cam_5"},{56,"cam_6"},{57,"cam_7"},{58,"cam_8"},{59,"cam_9"},
    {60,"stop_play"}
}};
inline const Key *find(std::uint16_t rawKey) {
    for(const auto &entry:inventory)if(entry.rawKey==rawKey)return &entry;
    return nullptr;
}
inline bool nativeWheelMode(std::uint16_t rawKey) {return rawKey>=28 && rawKey<=30;}
}
