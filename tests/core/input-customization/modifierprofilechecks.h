// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorprofiles.h"

namespace OpenGateTest {
template<class Check> void modifierProfileChecks(const QString &directory,Check check) {
    using namespace Unbound;
    const auto path=directory+"/modifier-profiles.json",exportPath=directory+"/modifier-export.json";
    const auto bytes=[](const QString &file){QFile f(file);return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray();};
    SpeedEditorProfiles profiles(path);check(profiles.create("Zoom modes").isEmpty(),"modifier profile fixture created");
    const auto id=profiles.activeId();
    const QJsonObject zoomOut{{"command","viewZoomSubZoomOut"}},zoomIn{{"command","viewZoomSubZoomIn"}},
        originalCut{{"command","fixture.originalCut"}},disabled{{"disabled",true}};
    check(profiles.setBehavior("smart_insrt","actions").isEmpty() &&
        profiles.assign("cut","press",originalCut).isEmpty() && profiles.assign("smart_insrt","press",zoomOut).isEmpty() &&
        profiles.assign("appnd","press",zoomIn).isEmpty(),"ordinary mappings remain valid version-1 data");
    const auto beforeUpgrade=bytes(path);
    check(profiles.assign("smart_insrt","double_press",disabled).isEmpty() &&
        QJsonDocument::fromJson(bytes(path)).object()["version"]==2,"Disabled explicitly upgrades to version 2");
    const auto backups=QDir(directory).entryList({"modifier-profiles.json.version-1-*"},QDir::Files);
    check(backups.size()==1 && bytes(directory+'/'+backups.first())==beforeUpgrade,"schema upgrade retains an exact independent version-1 backup");
    check(profiles.assign("appnd","double_press",disabled).isEmpty() && profiles.setBehavior("ripl_owr","mode").isEmpty() &&
        profiles.assign("ripl_owr","left",zoomOut).isEmpty() && profiles.assign("ripl_owr","right",zoomIn).isEmpty(),
        "sample zoom buttons and persistent mode round-trip without native double fallback");
    check(!profiles.assign("ripl_owr","double_press",disabled).isEmpty(),"mode keys cannot carry independent double press actions");
    check(profiles.setBehavior("cut","modifier").isEmpty() && profiles.assign("ripl_owr","left",{{"command","fixture.previousMarker"}},"cut").isEmpty() &&
        profiles.assign("ripl_owr","right",{{"command","fixture.nextMarker"}},"cut").isEmpty(),"CUT modifier supplies independent wheel directions");
    auto controls=profiles.current()["controls"].toObject();
    check(controls["cut"].toObject()["previous_behavior"]=="actions" &&
        controls["cut"].toObject()["gestures"].toObject()["press"]==originalCut &&
        controls["ripl_owr"].toObject()["gestures"].toObject()["left"]==zoomOut,"converting a modifier preserves prior key behavior and normal wheel assignments");
    const auto layers=controls["ripl_owr"].toObject()["modifiers"].toObject();
    check(profiles.setBehavior("cut","actions").isEmpty(),"modifier can return to its prior behavior");
    controls=profiles.current()["controls"].toObject();
    check(controls["cut"].toObject()["gestures"].toObject()["press"]==originalCut &&
        controls["ripl_owr"].toObject()["modifiers"]==layers,"disabling modifier retains dependent mappings inactive and restores its own action");
    check(profiles.setBehavior("cut","modifier").isEmpty() && profiles.save().isEmpty() && profiles.exportProfile(exportPath).isEmpty(),
        "modifier reenable/save/export succeeds");
    const auto saved=profiles.current();
    check(profiles.select("native").isEmpty() && profiles.select(id).isEmpty() && profiles.current()==saved,"Native/custom switch retains modifier layers");
    SpeedEditorProfiles restarted(path);check(restarted.current()==saved && !restarted.dirty(),"modifier and disabled mappings survive restart");
    check(profiles.rename("Original").isEmpty() && profiles.importProfile(exportPath).isEmpty() &&
        profiles.current()["controls"]==saved["controls"],"import preserves modifier definitions, inactive history and disabled gestures");
    check(profiles.assign("ripl_owr","left",{{"native",true}},"cut").isEmpty(),"explicit Native is distinct from normal-layer inheritance");
    check(profiles.assign("ripl_owr","left",{},"cut").isEmpty(),"reset modified gesture returns to ordinary assignment inheritance");
    controls=profiles.current()["controls"].toObject();
    check(!controls["ripl_owr"].toObject()["modifiers"].toObject()["cut"].toObject().contains("left") &&
        controls["ripl_owr"].toObject()["gestures"].toObject()["left"]==zoomOut,"modified reset preserves normal and opposite-direction mappings");
    check(!profiles.assign("ripl_owr","left",zoomOut,"ripl_owr").isEmpty() &&
        !profiles.assign("ripl_owr","left",zoomOut,"dial").isEmpty(),"self and dial modifiers are rejected");
    for(const auto &bad:QList<QJsonObject>{{{"disabled",false}},{{"disabled",true},{"command","x"}},{{"native",true},{"disabled",true}}})
        check(!SpeedEditorProfile::validateAssignment(bad).isEmpty(),"ambiguous disabled/native assignments rejected");
    auto forged=QJsonDocument::fromJson(bytes(exportPath)).object();forged["version"]=1;AtomicJsonFile::write(exportPath,forged);
    const auto beforeImport=bytes(path);
    check(!profiles.importProfile(exportPath).isEmpty() && bytes(path)==beforeImport,"version-1 import cannot smuggle extended assignments or modify saved data");
}
}
