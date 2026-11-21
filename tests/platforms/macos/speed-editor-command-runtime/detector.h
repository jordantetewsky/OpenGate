// SPDX-License-Identifier: MIT
#pragma once
#include "../../../../src/core/speededitorgesturesession.h"
#include <QList>
namespace {
struct Detector : Unbound::SpeedEditorGestureSession {
    Emit deliver;QList<bool> edges;bool doubles=false;
    Detector(bool doubles,Emit deliver):deliver(std::move(deliver)),doubles(doubles) {}
    void edge(bool down) override {edges.append(down);}
};
}
