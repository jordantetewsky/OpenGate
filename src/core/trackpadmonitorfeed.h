// SPDX-License-Identifier: MIT
#pragma once
#include "gesturespeed.h"
#include <QString>
#include <atomic>
#include <array>
#include <functional>

namespace Unbound {
// GUI-thread observer slot. The hardware thread checks only the atomic flag;
// the runtime prepares visual data exclusively while a monitor is visible.
class TrackpadMonitorFeed {
public:
    struct Frame {
        double x=0,y=0;
        int fingers=0,delta=0;
        QString page,action;
        std::array<float,8> points{};
        int pointCount=0;
        QString gesture={};
        double magnification=0;
        bool coasting=false;
        bool navigationStep=false;
        QString bindingSource{},failure{};
        GestureSpeed::Action speedAction=GestureSpeed::Action::None;
    };
    using Observer=std::function<void(const Frame &)>;
    static bool observed(){return enabled().load(std::memory_order_relaxed);}
    static void subscribe(Observer callback){observer()=std::move(callback);enabled().store(bool(observer()),std::memory_order_relaxed);}
    static void publish(const Frame &frame){if(observer())observer()(frame);}
private:
    static std::atomic<bool> &enabled(){static std::atomic<bool> value{false};return value;}
    static Observer &observer(){static Observer value;return value;}
};
}
