// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <iterator>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace Unbound::SpeedEditorHidReports {
// Decodes the observed Speed Editor input format without assigning command or
// gesture meaning. Each device owns its own pressed-set tracker.
struct Report {
    enum class Kind { Buttons, Dial, Auxiliary, Unknown, Truncated };
    Kind kind=Kind::Unknown;
    unsigned id=0;std::size_t offset=0,length=0;
    std::vector<std::uint16_t> keys;
    std::int32_t dialUnits=0;unsigned flags=0,counter=0;
};
inline std::vector<Report> decode(const unsigned char *bytes,std::size_t length) {
    std::vector<Report> result;
    for(std::size_t offset=0;offset<length;) {
        Report r;r.id=bytes[offset];r.offset=offset;
        r.length=r.id==4?13:r.id==3?7:r.id==10?5:0;
        if(!r.length) {r.kind=Report::Kind::Unknown;r.length=length-offset;result.push_back(r);break;}
        if(r.length>length-offset) {r.kind=Report::Kind::Truncated;r.length=length-offset;result.push_back(r);break;}
        if(r.id==4) {
            r.kind=Report::Kind::Buttons;
            for(unsigned i=0;i<6;++i) {
                const auto key=std::uint16_t(bytes[offset+1+2*i]) | (std::uint16_t(bytes[offset+2+2*i])<<8);
                if(key)r.keys.push_back(std::uint16_t(key));
            }
            std::sort(r.keys.begin(),r.keys.end());r.keys.erase(std::unique(r.keys.begin(),r.keys.end()),r.keys.end());
        } else if(r.id==3) {
            r.kind=Report::Kind::Dial;r.flags=bytes[offset+1];r.counter=bytes[offset+6];
            const auto u=std::uint32_t(bytes[offset+2]) | (std::uint32_t(bytes[offset+3])<<8) |
                (std::uint32_t(bytes[offset+4])<<16) | (std::uint32_t(bytes[offset+5])<<24);
            r.dialUnits=u<=0x7fffffffU?std::int32_t(u):std::int32_t(std::int64_t(u)-0x100000000LL);
        } else r.kind=Report::Kind::Auxiliary;
        result.push_back(r);offset+=r.length;
    }
    return result;
}
struct Edges {std::vector<std::uint16_t> down,up;bool baseline=false;};
class PressedSet {
public:
    Edges update(const std::vector<std::uint16_t> &keys) {
        Edges edges;edges.baseline=!observed;
        std::set_difference(keys.begin(),keys.end(),previous.begin(),previous.end(),std::back_inserter(edges.down));
        std::set_difference(previous.begin(),previous.end(),keys.begin(),keys.end(),std::back_inserter(edges.up));
        previous=keys;observed=true;return edges;
    }
    const std::vector<std::uint16_t> &held() const {return previous;}
private:
    bool observed=false;std::vector<std::uint16_t> previous;
};
} // namespace Unbound::SpeedEditorHidReports
