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
                  nativeLabel(entry.key,gesture)==entry.name,
                  "supported native operation identities fit the existing profile schema and label their default gesture");
    }
    const auto roll=find("speed-editor.native.roll");
    check(roll && roll->lifecycle==Lifecycle::BeginDialEnd && accepts(roll->id,"hold") &&
          !accepts(roll->id,"press") && accepts(roll->id,"left") && accepts(roll->id,"hold_left") &&
          operationRows(roll->id,"hold_left")==QStringList{"hold","hold_left","hold_right"} &&
          operationRows(roll->id,"left")==QStringList{"left","right"},
          "native ROLL assigns as a linked continuous hold or mode, never a one-shot");
    check(accepts("speed-editor.native.smart-insert","press") &&
          !accepts("speed-editor.native.smart-insert","double_press") &&
          !accepts("speed-editor.native.jog","left"),
          "whole native key and mode operations reject unverified gesture substitutions");
    check(nativeLabel("roll","hold_left")=="Roll — Hold + dial left" &&
          nativeLabel("jog","right")=="Jog — Dial right",
          "inherited directional behavior is named without promoting it to a whole-operation binding");
    check(nativeLabel("roll","double_press")=="Native double press — Roll" &&
          nativeLabel("cut","hold")=="Native hold — CUT" &&
          nativeLabel("unknown","press").isEmpty() && nativeLabel("cut","unknown").isEmpty(),
          "unknown gesture semantics retain honest physical-control labels instead of invented function names");
    check(nativeLabel("in","double_press")=="Clear In" && nativeCommandId("in","double_press")=="markResetIn" &&
          nativeLabel("out","double_press")=="Clear Out" && nativeCommandId("out","double_press")=="markResetOut" &&
          nativeLabel("esc","double_press")=="Undo" && nativeCommandId("esc","double_press")=="editUndo" &&
          nativeCommandId("audio_level","double_press")=="markAddMarkerCurrentSelected",
          "verified secondary gestures reveal their actual native action identities");
    check(nativeLabel("split","hold")=="Move" && nativeCommandId("split","hold")=="speed-editor.native.move" &&
          nativeCommandId("smart_insrt","double_press").isEmpty() && nativeCommandId("roll","double_press").isEmpty() &&
          nativeCommandId("trans","hold").isEmpty(),
          "MOVE has its recovered native operation identity while unknown gestures remain unaliased");
    for(const auto &key:QStringList{"trim_in","trim_out","slip_src","slip_dest","trans_dur","audio_level"}) {
        const auto descriptor=forKey(key);
        check(descriptor && descriptor->lifecycle==Lifecycle::BeginDialEnd &&
              nativeCommandId(key,"hold")==descriptor->id && nativeCommandId(key,"hold_left")==descriptor->id &&
              accepts(descriptor->id,"hold") && !accepts(descriptor->id,"press") &&
              !accepts(descriptor->id,"double_press") && accepts(descriptor->id,"hold_left") &&
              accepts(descriptor->id,"hold_right") && accepts(descriptor->id,"left"),
              "continuous operation descriptors share linked row semantics independently of platform execution eligibility");
    }
    check(nativeCommandId("in","press")=="markIn" && nativeCommandId("out","press")=="markOut" &&
          nativeCommandId("in","double_press")!="markResetInOut" &&
          nativeCommandId("out","double_press")!="markResetInOut" &&
          nativeCommandId("in","hold").isEmpty() && nativeCommandId("out","hold").isEmpty(),
          "individual IN/OUT gestures do not claim the separate paired-key Clear In and Out operation");
    check(nativeLabel("trim_in","press")=="Native single press — Trim In" &&
          nativeLabel("cam_9","double_press")=="Native double press — Camera 9" &&
          nativeCommandId("cam_9","double_press").isEmpty() &&
          nativeCommandId("source","double_press").isEmpty(),
          "recovered detector family names stay qualified when exact gesture semantics are unresolved");
    int families=0;
    for(const auto &key:Unbound::speedEditorControlIds()) {
        if(!operationFamily(key).isEmpty())++families;
        for(const auto &gesture:Unbound::SpeedEditorProfile::gestures(key=="dial"?"mode":"actions"))
            check(!nativeLabel(key,gesture).isEmpty(),"every physical gesture retains a truthful display fallback");
    }
    check(families==38 && operationFamily("cut").isEmpty() && operationFamily("unknown").isEmpty(),
          "38 recovered operation families remain distinct from complete 43-button gesture coverage");
    check(nativeLabel("sync_bin","press")=="Native single press — Sync Bin" &&
          nativeCommandId("sync_bin","press").isEmpty() && !forKey("sync_bin"),
          "Sync Bin family display does not invent a context-independent command or lifecycle");
    check(nativeLabel("dis","press")=="Native single press — Dissolve" &&
          nativeLabel("smth_cut","press")=="Native single press — Smooth Cut" &&
          nativeCommandId("dis","press").isEmpty() && nativeCommandId("smth_cut","press").isEmpty(),
          "native transition menu names qualify family display without inventing transferable commands");
    check(find("Go to Nearest Edit")==nullptr && label("resolve.some-command").isEmpty() &&
          !accepts("speed-editor.native.unknown","press"),
          "native descriptors do not alias keyboard approximations or unknown operations");
}
}
