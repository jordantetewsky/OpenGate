// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentrowfixture.h"
#include "dialogfixture.h"
namespace OpenGateTest {
template<class SelectCommand,class Check> void modifierUiChecks(Unbound::SpeedEditorCustomization &view,
    const std::shared_ptr<Unbound::SpeedEditorProfiles> &owner,SelectCommand selectCommand,DialogFixture &dialogs,Check check) {
    auto diagram=dynamic_cast<Unbound::SpeedEditorDiagram *>(view.findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto behavior=view.findChild<QComboBox *>("openGateSpeedEditorBehaviorPreview");

    const auto selectKey=[&](const QString &id){if(diagram->selectedKey()!=id)diagram->button(id)->click();};
    selectKey("cut");behavior->setCurrentIndex(behavior->findData("modifier"));
    check(owner->current()["controls"].toObject()["cut"].toObject()["behavior"]=="modifier" &&
        view.findChild<QLabel *>("openGateSpeedEditorBehaviorHelp")->text().contains("hold CUT"),"Use as modifier dropdown saves CUT and explains held alternate functions");
    check(assignmentRows(&view)->isHidden(),"modifier view hides empty assignment table and its divider");
    selectKey("shtl");auto rows=assignmentRows(&view);
    check(rows->topLevelItemCount()==1 && rows->topLevelItem(0)->child(0)->childCount()==2 && rows->topLevelItem(0)->child(1)->childCount()==2 &&
        rows->topLevelItem(0)->child(1)->text(0)=="While CUT is held","normal and modified wheel direction pairs are visible together");
    chooseAssignment(&view,"left");selectCommand(4);
    chooseAssignment(&view,"right");selectCommand(5);
    chooseAssignment(&view,"left","cut");selectCommand(2);
    chooseAssignment(&view,"right","cut");selectCommand(3);
    check(assignmentDisplays(&view,"left","Previous Edit") &&
        assignmentDisplays(&view,"left","Previous Marker","cut") &&
        assignmentDisplays(&view,"right","Next Edit") &&
        assignmentDisplays(&view,"right","Next Marker","cut"),"row assignment edits the selected modifier layer without replacing normal wheel behavior");
    if(const auto path=qEnvironmentVariable("OPENGATE_MODIFIER_SNAPSHOT");!path.isEmpty()) {
        QApplication::processEvents();check(view.grab().save(path),"modifier rows captured for visual review");
    }
    const auto layered=owner->current()["controls"].toObject()["shtl"].toObject();
    selectKey("cut");
    dialogs.expected=[&](QMessageBox *message){
        check(message->informativeText().contains("SHTL") && message->informativeText().contains("saved but inactive") &&
            message->detailedText().contains("Dial left"),"modifier removal explains and lists affected bindings");
        message->button(QMessageBox::Cancel)->click();
    };
    behavior->setCurrentIndex(0);
    check(behavior->currentData()=="modifier","cancel keeps modifier configuration unchanged");
    dialogs.expected=[](QMessageBox *message){for(auto button:message->buttons())if(button->text()=="Disable Modifier"){button->click();return;}};
    behavior->setCurrentIndex(0);
    check(owner->current()["controls"].toObject()["shtl"]==layered,"confirmed disable preserves normal and modified assignments");
    selectKey("shtl");
    check(assignmentRows(&view)->topLevelItem(0)->childCount()==2 &&
        !assignmentCell(&view,"left","cut") && !diagram->button("shtl")->toolTip().contains("While CUT"),
        "disabled modifier rows and hover details disappear while saved assignments remain");
    selectKey("cut");behavior->setCurrentIndex(2);selectKey("shtl");
    check(!assignmentRows(&view)->topLevelItem(0)->child(1)->text(0).contains("inactive") &&
        assignmentDisplays(&view,"left","Previous Marker","cut"),"re-enabling modifier restores the retained assignment layer");
    selectKey("smart_insrt");auto doublePress=assignmentChoice(&view,"double_press");doublePress->setCurrentIndex(doublePress->findData("disabled"));
    check(owner->current()["controls"].toObject()["smart_insrt"].toObject()["gestures"].toObject()["double_press"].toObject()["disabled"]==true &&
        assignmentChoice(&view,"press")->currentData()=="native","Disabled double press is explicit and leaves single press independent");
    check(diagram->button("smart_insrt")->secondaryAssignmentLabel()=="Disabled" &&
        diagram->button("smart_insrt")->assignmentLabel().isEmpty() &&
        diagram->button("smart_insrt")->toolTip().contains("Double press: Disabled"),
        "disabled double press appears only on the keycap front edge and full tooltip");
    auto press=assignmentChoice(&view,"press");press->setCurrentIndex(press->findData("disabled"));
    check(diagram->button("smart_insrt")->assignmentLabel()=="Disabled","disabled single press appears on top face");
}
}
