// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitornativecommands.h"
#include <QSet>

namespace OpenGateTest {
template<class Check> void speedEditorNativeCommandChecks(Check check) {
    using namespace Unbound::SpeedEditorNativeCommands;
    QSet<QString> identities;
    for(const auto &entry:entries()) {
        check(entry.id.startsWith("speed-editor.native.") && !identities.contains(entry.id),
              "native operation descriptors have distinct persistent identities separate from QAction IDs");
        identities.insert(entry.id);
        check(Unbound::speedEditorControlIds().contains(entry.key) && !entry.name.isEmpty() &&
              !entry.semantics.isEmpty() && !entry.evidence.isEmpty(),
              "native operation descriptors refer to real controls and retain evidence/semantics");
        for(const auto &gesture:entry.supportedGestures)
            check(Unbound::SpeedEditorProfile::validateAssignment({{"command",entry.id}}).isEmpty() &&
                  (forKey(entry.key)!=&entry || nativeLabel(entry.key,gesture)==entry.name),
                  "supported native operation identities fit the existing profile schema and label their default gesture");
    }
    const auto roll=find("speed-editor.native.roll");
    check(roll && roll->lifecycle==Lifecycle::BeginDialEnd && accepts(roll->id,"hold") &&
          !accepts(roll->id,"press") && !accepts(roll->id,"left") && !accepts(roll->id,"hold_left"),
          "native ROLL cannot be assigned as a one-shot or incomplete directional update");
    check(accepts("speed-editor.native.smart-insert","press") &&
          !accepts("speed-editor.native.smart-insert","double_press") &&
          !accepts("speed-editor.native.jog","left"),
          "whole native key and mode operations reject unverified gesture substitutions");
    check(nativeLabel("roll","hold_left")=="Roll — Hold + dial left" &&
          nativeLabel("jog","right")=="Jog — Dial right",
          "inherited directional behavior is named without promoting it to a whole-operation binding");
    check(nativeLabel("roll","double_press")=="Native double press — ROLL" &&
          nativeLabel("cut","hold")=="Native hold — CUT" &&
          nativeLabel("unknown","press").isEmpty() && nativeLabel("cut","unknown").isEmpty(),
          "unknown gesture semantics retain honest physical-control labels instead of invented function names");
    check(nativeLabel("in","double_press")=="Clear In" && nativeCommandId("in","double_press")=="markResetIn" &&
          nativeLabel("out","double_press")=="Clear Out" && nativeCommandId("out","double_press")=="markResetOut" &&
          nativeLabel("esc","double_press")=="Undo" && nativeCommandId("esc","double_press")=="editUndo" &&
          nativeCommandId("audio_level","double_press")=="markAddMarkerCurrentSelected",
          "verified secondary gestures reveal their actual native action identities");
    check(nativeLabel("split","hold")=="Move" && nativeCommandId("split","hold").isEmpty() &&
          nativeCommandId("smart_insrt","double_press").isEmpty() && nativeCommandId("roll","double_press").isEmpty() &&
          nativeCommandId("trans","hold").isEmpty(),
          "display-only held operations and unknown secondary gestures never reveal unrelated primary actions");
    check(find("Go to Nearest Edit")==nullptr && label("resolve.some-command").isEmpty() &&
          !accepts("speed-editor.native.unknown","press"),
          "native descriptors do not alias keyboard approximations or unknown operations");
}
}
