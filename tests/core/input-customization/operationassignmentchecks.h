// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentrowfixture.h"
#include "../../../src/core/speededitorcustomization.h"

namespace OpenGateTest {
template<class Check> void operationAssignmentChecks(Unbound::SpeedEditorCustomization &view,
        const std::shared_ptr<Unbound::SpeedEditorProfiles> &owner,Check check) {
    using namespace Unbound;
    auto diagram=dynamic_cast<SpeedEditorDiagram *>(view.findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto browser=dynamic_cast<NativeCommandBrowser *>(view.findChild<QWidget *>("openGateDeviceCommandBrowser"));
    auto commands=view.findChild<QTreeView *>("openGateDeviceCommands");
    const auto select=[&](const QString &gesture,const QString &id) {
        chooseAssignment(&view,gesture);
        check(browser->revealCommand(id),"continuous function is selectable in Speed Editor command category");
        commands->clicked(commands->currentIndex());QApplication::processEvents();
    };
    diagram->button("cam_8")->click();select("hold","speed-editor.native.move");
    for(const auto &part:QStringList{"hold","hold_left","hold_right"})
        check(assignmentDisplays(&view,part,"Move") && assignmentChoice(&view,part)->currentData()=="custom",
            "choosing MOVE for Hold fills visible linked function rows");
    auto cell=assignmentCell(&view,"hold");
    check(!cell->findChild<QCheckBox *>()->isVisible(),"continuous native function does not offer one-shot repeat controls");
    cell->findChild<QToolButton *>("openGateSpeedEditorClearAssignment")->click();QApplication::processEvents();
    const auto cleared=owner->current().value("controls").toObject().value("cam_8").toObject().value("gestures").toObject();
    for(const auto &part:QStringList{"hold","hold_left","hold_right"})
        check(cleared.value(part).toObject().value("unassigned")==true,"remove clears entire linked function without leaving a partial edit transaction");
    select("hold","speed-editor.native.audio-level");
    check(assignmentDisplays(&view,"hold_left","Audio Level") && assignmentDisplays(&view,"hold_right","Audio Level"),
        "immediate reassignment after removal replaces native function without reopening editor");
    check(owner->setBehavior("cam_7","mode").isEmpty(),"chosen arbitrary key can become a native-function mode");
    diagram->button("cam_7")->click();select("left","speed-editor.native.roll");
    check(assignmentDisplays(&view,"left","Roll") && assignmentDisplays(&view,"right","Roll"),
        "choosing native function for a mode fills both visible directions");
    auto choice=assignmentChoice(&view,"right");choice->setCurrentIndex(choice->findData("disabled"));QApplication::processEvents();
    check(assignmentChoice(&view,"left")->currentData()=="disabled" && assignmentChoice(&view,"right")->currentData()=="disabled",
        "disabling a native-function mode disables its linked pair together");
    owner->resetKey("cam_7");owner->resetKey("cam_8");
    owner->setBehavior("cam_9","modifier");
    owner->assign("cam_8","hold",{{"command","speed-editor.native.move"}});
    owner->assign("cam_8","hold",{{"command","speed-editor.native.roll"}},"cam_9");
    owner->assign("cam_8","hold_left",{{"unassigned",true}},"cam_9","ColorNodes");
    const auto scoped=owner->current().value("controls").toObject().value("cam_8").toObject();
    const auto local=scoped.value("contexts").toObject().value("ColorNodes").toObject()
        .value("modifiers").toObject().value("cam_9").toObject();
    for(const auto &part:QStringList{"hold","hold_left","hold_right"}) {
        check(local.value(part).toObject().value("unassigned")==true,
            "clearing inherited modified operation clears its linked rows only in selected panel context");
        check(scoped.value("gestures").toObject().value(part).toObject().value("command")=="speed-editor.native.move" &&
              scoped.value("modifiers").toObject().value("cam_9").toObject().value(part).toObject().value("command")=="speed-editor.native.roll",
            "panel edit preserves normal and modified Application native operations");
    }
    owner->resetKey("cam_8");owner->resetKey("cam_9");diagram->button("cam_1")->click();
}
}
