// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentrowfixture.h"
namespace OpenGateTest {
template<class Choose,class Check> void speedEditorHoldRepeatChecks(QWidget *view,
        const std::shared_ptr<Unbound::SpeedEditorProfiles> &profiles,Choose choose,Check check) {
    chooseAssignment(view,"hold");choose(0);
    auto cell=assignmentCell(view,"hold");
    auto toggle=cell->findChild<QCheckBox *>("openGateHoldRepeatEnabled");
    auto rate=cell->findChild<QSpinBox *>("openGateHoldRepeatRate");
    check(toggle && rate && toggle->isEnabled(),"custom Hold exposes a repeat setting beside its assignment");
    if(!toggle||!rate)return;
    toggle->setChecked(true);rate->setValue(17);
    const auto held=[&]{return profiles->current()["controls"].toObject()["cam_1"].toObject()["gestures"].toObject()["hold"].toObject();};
    check(held()["repeat_per_second"]==17,"repeat rate writes through the existing profile owner");
    chooseAssignment(view,"hold");choose(1);
    check(held()["repeat_per_second"]==17 && held()["command"]=="fixture.command.1","replacing Hold command preserves its saved repeat rate");
    auto choice=assignmentChoice(view,"hold");choice->setCurrentIndex(choice->findData("disabled"));
    check(held()==QJsonObject{{"disabled",true}} && !toggle->isEnabled(),"disabling Hold clears repeat and disables its settings");
}
}
