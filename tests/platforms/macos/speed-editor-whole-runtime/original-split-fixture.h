// SPDX-License-Identifier: MIT
#pragma once
#include "../../../../src/platforms/macos/speededitororiginalsplit.h"
#include <stdexcept>

namespace OriginalSplitFixture {
namespace Split=Unbound::MacSpeedEditorOriginalSplit;
struct Fixture {
    QObject owner,detector,other;
    Split::Snapshot value;
    Split::Snapshot detached;
    QString admission;
    int downs=0,ups=0,effects=0,cancels=0;
    bool failCancel=false,failUp=false;
    std::function<void()> duringDown,duringUp;
    Fixture() {
        value.owner=&owner;value.detector=&detector;value.target=7;value.page=2;
        value.valid=value.idle=value.gate=true;value.flags=1;
    }
    Split::Api api() {
        return {[this]{return admission;},[this]{return value;},
            [this](QObject *expected,bool pressed) {
                if(expected!=value.owner)throw std::runtime_error("wrong owner");
                if(pressed) {
                    ++downs;if(!value.detector)value.detector=&detector;value.state=0;value.result=0;value.timer=12;
                    if(duringDown)duringDown();
                } else {
                    ++ups;
                    if(!failUp) {value.state=1;value.timer=0;value.result=1;++effects;}
                    if(duringUp)duringUp();
                }
            },[this](QObject *expected) {
                auto &current=detached.detector==expected?detached:value;
                if(expected!=current.detector)throw std::runtime_error("wrong detector");
                ++cancels;
                if(!failCancel) {current.timer=0;current.state=-1;current.result=-1;}
            },[this](QPointer<QObject> expected) {
                if(expected && expected==detached.detector)return detached;
                if(expected && expected==value.detector) {auto out=value;out.valid=true;return out;}
                return Split::Snapshot{};
            }};
    }
};
}
