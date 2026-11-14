// SPDX-License-Identifier: MIT
#pragma once
#include <atomic>
#include <cstdint>
#include <limits>

namespace Unbound {
// Admission for reusable capture storage. The GUI thread owns arm/disarm/reset;
// callbacks carry an epoch so a delayed old callback cannot enter a new capture.
class SpeedEditorCaptureEpoch {
public:
    using Token=std::uint64_t;
    Token token() const {const auto value=epoch.load();return value&1?value:0;}
    bool idle() const {return !token() && !writers.load();}
    unsigned inFlight() const {return writers.load();}
    bool arm() {
        auto value=epoch.load();
        if((value&1) || writers.load() || value==std::numeric_limits<Token>::max()-1)return false;
        return epoch.compare_exchange_strong(value,value+1);
    }
    void disarm() {
        auto value=epoch.load();
        while((value&1) && !epoch.compare_exchange_weak(value,value+1)) {}
    }
    class Writer {
    public:
        Writer(SpeedEditorCaptureEpoch &owner,Token token):gate(owner) {
            if(!token)return;
            gate.writers.fetch_add(1);
            admitted=gate.epoch.load()==token;
            if(!admitted)gate.writers.fetch_sub(1);
        }
        ~Writer() {if(admitted)gate.writers.fetch_sub(1);}
        Writer(const Writer &)=delete;
        Writer &operator=(const Writer &)=delete;
        explicit operator bool() const {return admitted;}
    private:
        SpeedEditorCaptureEpoch &gate;
        bool admitted=false;
    };
private:
    std::atomic<Token> epoch{0};
    std::atomic<unsigned> writers{0};
};
}
