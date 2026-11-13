// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorhidreports.h"
#include <cstdio>
#include <array>
#include <vector>
using namespace Unbound::SpeedEditorHidReports;
int main() {
    int failures=0;
    const auto check=[&](bool value,const char *name){if(!value){++failures;std::fprintf(stderr,"FAIL: %s\n",name);}};
    // Every possible nonzero uint16 raw identity is retained, not a six-key whitelist.
    for(unsigned key=1;key<=65535;++key) {
        std::array<unsigned char,13> bytes{};bytes[0]=4;bytes[1]=key&255;bytes[2]=key>>8;
        const auto parsed=decode(bytes.data(),bytes.size());
        if(parsed.size()!=1 || parsed[0].keys!=std::vector<std::uint16_t>{std::uint16_t(key)}) {check(false,"every raw button identity is retained");break;}
    }
    std::array<unsigned char,13> chord{{4,43,0,28,0,11,0,43,0,0,0,1,0}};
    const auto parsed=decode(chord.data(),chord.size());
    check(parsed[0].keys==std::vector<std::uint16_t>({1,11,28,43}),"complete simultaneous pressed set, zeros/duplicates normalized");
    PressedSet tracker;const auto first=tracker.update(parsed[0].keys);
    check(first.baseline && first.down==parsed[0].keys && first.up.empty(),"initial pressed set is explicitly baseline, not assumed physical down");
    const auto repeated=tracker.update(parsed[0].keys);check(repeated.down.empty() && repeated.up.empty(),"held report does not create repeated press edges");
    const auto changed=tracker.update({11,29});check(changed.down==std::vector<std::uint16_t>{29} && changed.up==std::vector<std::uint16_t>({1,28,43}),"chord changes report all release/down differences");
    const auto neutral=tracker.update({});check(neutral.up==std::vector<std::uint16_t>({11,29}),"neutral report releases every held button");
    const std::array<unsigned char,7> dial{{3,3,0,240,255,255,7}};const auto turn=decode(dial.data(),dial.size());
    check(turn.size()==1 && turn[0].dialUnits==-4096 && turn[0].flags==3 && turn[0].counter==7,"signed dial movement and flags preserved");
    std::vector<unsigned char> combined(chord.begin(),chord.end());combined.insert(combined.end(),dial.begin(),dial.end());
    check(decode(combined.data(),combined.size()).size()==2,"compound input report decodes every complete packet");
    for(std::size_t n=1;n<13;++n)check(decode(chord.data(),n)[0].kind==Report::Kind::Truncated,"truncated button packet never mutates pressed state");
    const unsigned char unknown[]{99,4,1};const auto other=decode(unknown,sizeof(unknown));check(other.size()==1 && other[0].kind==Report::Kind::Unknown,"unknown data is retained without interpreting interior bytes as button state");
    check(decode(nullptr,0).empty(),"empty input is safe");
    std::printf("speed editor HID report failures=%d\n",failures);return failures?1:0;
}
