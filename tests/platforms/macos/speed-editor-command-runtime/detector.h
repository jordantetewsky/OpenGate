// SPDX-License-Identifier: MIT
#pragma once
#include "../../../../src/core/speededitorgesturesession.h"
#include <QList>
namespace {
struct Detector : Unbound::SpeedEditorGestureSession {
    Emit deliver;std::function<void()> onDown;QList<bool> edges;bool doubles=false,pending=false;Unbound::SpeedEditorGesturePolicy policy;
    Detector(Unbound::SpeedEditorGesturePolicy policy,Emit deliver):deliver(std::move(deliver)),doubles(policy),policy(policy) {}
    void edge(bool down) override {edges.append(down);if(down && onDown)onDown();}
    bool pendingRecognition() const override {return pending;}
};
}
