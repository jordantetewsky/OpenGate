// SPDX-License-Identifier: MIT
#pragma once
#include "checks.h"
#include <fstream>
#include <set>
#include <sstream>

namespace ReportFilterTests {
inline void replayChecks(const char *path) {
    std::ifstream input(path);check(bool(input),"captured replay fixture opens");
    Filter native,custom;custom.publish(allKeys(),999);
    std::set<std::uint64_t> connected;
    std::set<std::uint16_t> observed,owned;
    std::size_t reports=0,wheels=0;
    for(std::string line;std::getline(input,line);) {
        if(line.empty() || line.front()=='#')continue;
        unsigned session=0,device=0,index=0;std::string hex;
        std::istringstream row(line);row>>session>>device>>index>>hex;
        check(bool(row) && hex.size()%2==0,"captured fixture record is complete");
        Bytes bytes;
        for(std::size_t i=0;i<hex.size();i+=2)bytes.push_back(static_cast<unsigned char>(std::stoul(hex.substr(i,2),nullptr,16)));
        const auto generation=std::uint64_t(session)*100+device;
        if(connected.insert(generation).second) {native.connect(generation);custom.connect(generation);}
        const auto untouched=send(native,bytes,generation);
        check(untouched.accepted && untouched.unchanged && untouched.eventCount==0,"recorded input in Native mode is byte-identical with no custom commands");
        const auto mapped=send(custom,bytes,generation);
        check(mapped.accepted && !*custom.failure(),"recorded input passes structural and ownership validation");
        for(std::size_t i=0;i<mapped.eventCount;++i) {
            const auto &event=mapped.events[i];
            if(event.kind==Filter::Kind::Wheel)++wheels;
            else if(event.pressed)owned.insert(event.rawKey);
            check(custom.current(event),"recorded custom event carries current registration/profile ownership");
        }
        if(bytes.front()==4) {
            for(std::size_t i=1;i<13;i+=2) {
                const auto key=std::uint16_t(bytes[i]) | (std::uint16_t(bytes[i+1])<<8);
                if(key)observed.insert(key);
            }
            check(same(mapped,buttons()),"recorded custom button snapshots cannot reach original native key actions");
        }
        ++reports;
    }
    check(reports==940 && observed.size()==43 && owned.size()==43 && wheels>0,
        "both retained captures replay all43 physical IDs and actual recorded wheel deltas");
    std::printf("captured replay: %zu reports, %zu physical keys, %zu owned keys, %zu wheel records\n",
        reports,observed.size(),owned.size(),wheels);
}
}
