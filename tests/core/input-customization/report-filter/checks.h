// SPDX-License-Identifier: MIT
#pragma once
#include "../../../../src/core/speededitorreportfilter.h"
#include <cstdio>
#include <initializer_list>
#include <string>

namespace ReportFilterTests {
using Filter=Unbound::SpeedEditorReportFilter;
using Bytes=std::vector<unsigned char>;
inline int checks=0,failures=0;
inline void check(bool pass,const char *message) {
    ++checks;if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}
}
inline Bytes buttons(std::initializer_list<std::uint16_t> keys={}) {
    Bytes result(13,0);result[0]=4;std::size_t slot=1;
    for(const auto key:keys) {result[slot++]=key&255;result[slot++]=key>>8;}
    return result;
}
inline Bytes wheel(std::int32_t units=4096,unsigned char flags=2) {
    const auto u=std::uint32_t(units);
    return {3,flags,static_cast<unsigned char>(u),static_cast<unsigned char>(u>>8),
        static_cast<unsigned char>(u>>16),static_cast<unsigned char>(u>>24),255};
}
inline Bytes join(Bytes first,const Bytes &second) {first.insert(first.end(),second.begin(),second.end());return first;}
inline Filter::Batch send(Filter &filter,const Bytes &bytes,std::uint64_t device=1,
                         const Unbound::SpeedEditorNativeSource::Reader &readNative={}) {
    return filter.process(device,bytes.data(),bytes.size(),readNative);
}
inline bool same(const Filter::Batch &batch,const Bytes &bytes) {
    return batch.length==bytes.size() && bytes.size()<=batch.bytes.size() &&
        std::equal(bytes.begin(),bytes.end(),batch.bytes.begin());
}
inline bool contains(const std::array<std::uint16_t,6> &keys,std::size_t count,std::uint16_t key) {
    return std::find(keys.begin(),keys.begin()+count,key)!=keys.begin()+count;
}
inline std::vector<Filter::Mapping> allKeys() {
    std::vector<Filter::Mapping> result;
    for(const auto &entry:Unbound::SpeedEditorPhysicalKeys::inventory)result.push_back({entry.rawKey,100ULL+entry.rawKey});
    return result;
}
}
