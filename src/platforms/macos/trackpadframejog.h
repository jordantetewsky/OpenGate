// SPDX-License-Identifier: MIT
#pragma once
#include "../../core/nativecommanddispatch.h"
#include "../../core/pagecontext.h"
#include "../../core/textediting.h"

namespace Unbound {
// Resolve exposes its frame-step actions on both Edit presentations. Resolve
// owns transport state and the active viewer. Only borrow the actions for the
// duration of the gesture, and stop if a modal or editor takes focus.
class TrackpadFrameJog {
public:
    explicit TrackpadFrameJog(NativeCommandDispatch dispatch=NativeCommandDispatch::menuActions())
        : dispatch(std::move(dispatch)) {}
    QString readiness() const {
        for (const auto &command : {forward(),reverse()}) {
            const auto result=dispatch.inspect(command);
            if (result.status!=NativeCommandDispatch::Status::Supported) return result.reason;
        }
        return "Resolve frame-step actions available. Live jog delivery has not been tested.";
    }
    QString move(int delta) {
        if (!delta || delta < -120 || delta > 120) return "Invalid jog delta.";
        const auto command=delta>0 ? forward() : reverse();
        auto &binding=delta>0 ? next : previous;
        for (int step=0; step<std::abs(delta); ++step) {
            if (!qApp || QCoreApplication::closingDown() || QApplication::activePopupWidget() ||
                QApplication::activeModalWidget() || textEditor(QApplication::focusWidget()))
                return "Resolve is not ready for frame stepping.";
            const auto result=dispatch.repeat(command,binding);
            if (result.status!=NativeCommandDispatch::Status::Invoked) return result.reason;
        }
        return {};
    }
    void reset() { next={}; previous={}; }
private:
    NativeCommandDispatch dispatch;
    NativeCommandDispatch::Repeated next, previous;
    static NativeCommandDispatch::Command forward() {
        return {"controlStepForward","controlStepForward",{}};
    }
    static NativeCommandDispatch::Command reverse() {
        return {"controlStepReverse","controlStepReverse",{}};
    }
};
}
