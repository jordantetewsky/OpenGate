// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentrowfixture.h"
#include "../../../src/core/speededitorcustomization.h"
#include "../../../src/core/speededitorruntimebindings.h"

namespace OpenGateTest {
template<class Check> void operationAssignmentChecks(Unbound::SpeedEditorCustomization &view,
        const std::shared_ptr<Unbound::SpeedEditorProfiles> &owner,const QString &path,Check check) {
    using namespace Unbound;
    auto diagram=dynamic_cast<SpeedEditorDiagram *>(view.findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto browser=dynamic_cast<NativeCommandBrowser *>(view.findChild<QWidget *>("openGateDeviceCommandBrowser"));
    auto commands=view.findChild<QTreeView *>("openGateDeviceCommands");
    const auto select=[&](const QString &gesture,const QString &id) {
        chooseAssignment(&view,gesture);
        check(browser->revealCommand(id),"continuous function is selectable in Speed Editor command category");
        commands->clicked(commands->currentIndex());QApplication::processEvents();
    };
    const auto saved=[&] {
        const auto expected=owner->current();const auto result=owner->save();SpeedEditorProfiles reopened(path);
        return result.isEmpty() && reopened.error().isEmpty() && reopened.committedProfile()==expected;
    };
    owner->resetKey("cam_8");diagram->button("cam_8")->click();select("hold","speed-editor.native.move");
    check(assignmentDisplays(&view,"hold","Move") && assignmentChoice(&view,"hold")->currentData()=="custom" &&
        assignmentChoice(&view,"hold_left")->currentData()=="native" && assignmentChoice(&view,"hold_right")->currentData()=="native",
        "choosing MOVE for Hold changes only selected row and leaves both directions Native");
    check(owner->current()["controls"].toObject()["cam_8"].toObject()["gestures"].toObject().size()==1 && saved(),
        "one continuous assignment from Native defaults survives exact Save and reopen");
    auto cell=assignmentCell(&view,"hold");
    check(!cell->findChild<QCheckBox *>()->isVisible(),"continuous native function does not offer one-shot repeat controls");
    select("hold_left","speed-editor.native.roll");
    check(assignmentDisplays(&view,"hold","Move") && assignmentDisplays(&view,"hold_left","Roll") &&
        assignmentChoice(&view,"hold_right")->currentData()=="native","separate continuous direction keeps independently assigned Hold and Native opposite direction");
    assignmentCell(&view,"hold")->findChild<QToolButton *>("openGateSpeedEditorClearAssignment")->click();QApplication::processEvents();
    const auto cleared=owner->current()["controls"].toObject()["cam_8"].toObject()["gestures"].toObject();
    check(cleared["hold"].toObject()["unassigned"]==true && cleared["hold_left"].toObject()["command"]=="speed-editor.native.roll" &&
        !cleared.contains("hold_right"),"remove clears selected continuous Hold without changing custom or Native sibling directions");
    select("hold","speed-editor.native.audio-level");
    check(assignmentDisplays(&view,"hold","Audio Level") && assignmentDisplays(&view,"hold_left","Roll") &&
        assignmentChoice(&view,"hold_right")->currentData()=="native" && saved(),"reassignment and Save preserve sibling gestures without reopening editor");
    check(owner->setBehavior("cam_7","mode").isEmpty(),"chosen arbitrary key can become a native-function mode");
    diagram->button("cam_7")->click();select("left","speed-editor.native.roll");
    check(assignmentDisplays(&view,"left","Roll") && assignmentChoice(&view,"right")->currentData()=="native",
        "choosing a continuous mode direction preserves Native opposite direction");
    auto choice=assignmentChoice(&view,"right");choice->setCurrentIndex(choice->findData("disabled"));QApplication::processEvents();
    check(assignmentDisplays(&view,"left","Roll") && assignmentChoice(&view,"right")->currentData()=="disabled" && saved(),
        "disabling opposite mode direction leaves selected continuous function unchanged after Save");
    owner->resetKey("cam_7");owner->resetKey("cam_8");owner->setBehavior("cam_9","modifier");
    for(const auto &part:QStringList{"hold","hold_left","hold_right"}) {
        owner->assign("cam_8",part,{{"command","speed-editor.native.move"}});
        owner->assign("cam_8",part,{{"command","speed-editor.native.roll"}},"cam_9");
    }
    const auto before=owner->current()["controls"].toObject()["cam_8"].toObject();
    owner->assign("cam_8","hold_left",{{"unassigned",true}},"cam_9","ColorNodes");
    auto scoped=owner->current()["controls"].toObject()["cam_8"].toObject();
    const auto local=scoped["contexts"].toObject()["ColorNodes"].toObject()["modifiers"].toObject()["cam_9"].toObject();
    check(local.size()==1 && local["hold_left"].toObject()["unassigned"]==true &&
        scoped["gestures"]==before["gestures"] && scoped["modifiers"]==before["modifiers"],
        "removing one inherited modified direction writes only selected panel row and preserves Application layers exactly");
    auto binding=SpeedEditorRuntimeBindings(owner->current());
    check(binding.resolve("cam_8","hold",{"ColorNodes"},{"cam_9"}).commandId=="speed-editor.native.roll" &&
        binding.resolve("cam_8","hold_right",{"ColorNodes"},{"cam_9"}).commandId=="speed-editor.native.roll",
        "untouched panel modifier siblings continue inheriting their assigned continuous function");
    owner->assign("cam_8","hold_left",{{"command","speed-editor.native.audio-level"}},"cam_9","ColorNodes");
    check(saved(),"one modified contextual continuous reassignment persists exactly");
    owner->assign("cam_8","hold_left",{},"cam_9","ColorNodes");
    check(owner->current()["controls"].toObject()["cam_8"].toObject()==before && saved(),
        "removing contextual override restores inheritance without changing other continuous assignments");
    owner->resetKey("cam_8");owner->resetKey("cam_9");diagram->button("cam_1")->click();
}
}
