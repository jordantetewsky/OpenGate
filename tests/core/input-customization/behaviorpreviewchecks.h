// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorcustomization.h"
#include "assignmentrowfixture.h"
namespace OpenGateTest {
template<class Check> void speedEditorBehaviorPreviewChecks(QWidget *page,Check check) {
    auto diagram=dynamic_cast<Unbound::SpeedEditorDiagram *>(page->findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto behavior=page->findChild<QComboBox *>("openGateSpeedEditorBehaviorPreview");
    auto rows=assignmentRows(page);auto help=page->findChild<QLabel *>("openGateSpeedEditorBehaviorHelp");
    check(diagram && behavior && rows && help,"preview exposes behavior and visible assignment rows");
    if(!diagram||!behavior||!rows||!help)return;
    diagram->clearSelection();
    check(!behavior->isEnabled() && help->text().isEmpty() && rows->topLevelItemCount()==0,"empty selection preserves assignment area without irrelevant controls");
    diagram->button("smart_insrt")->click();
    check(behavior->currentText()=="Button actions" && behavior->isEnabled() && help->text().contains("Disabled"),"ordinary button shows action rows");
    QStringList options;
    for(int i=0;i<rows->topLevelItem(0)->childCount();++i)options.append(rows->topLevelItem(0)->child(i)->text(0));
    check(options==QStringList{"Single press","Double press","Hold","Hold + dial left","Hold + dial right"},"all five gesture assignments appear together without a dropdown");
    for(const auto &id:Unbound::SpeedEditorProfile::gestures("actions"))
        check(assignmentChoice(page,id)->currentData()=="native","each row independently displays Native");
    behavior->setCurrentIndex(1);
    check(!help->text().isEmpty() && rows->topLevelItemCount()==1 && rows->topLevelItem(0)->childCount()==2 && rows->topLevelItem(0)->child(0)->text(0)=="Dial left" && rows->topLevelItem(0)->child(1)->text(0)=="Dial right",
        "Jogwheel mode shows both directional assignments together");
    behavior->setCurrentIndex(2);
    check(rows->topLevelItemCount()==0 && help->text().contains("Shift or Control") && help->text().contains("SMART INSRT") && help->text().contains("across this Speed Editor profile"),
        "Use as modifier explains held alternate functions using the selected physical key name");
    behavior->setCurrentIndex(0);
    check(help->text().contains("Native") && rows->topLevelItemCount()==1 && rows->topLevelItem(0)->childCount()==5,"switching back restores all action rows");
    diagram->button("jog")->click();
    check(behavior->currentText()=="Jogwheel mode" && !help->text().isEmpty(),"native Jog retains its mode role");
    diagram->clearSelection();
    check(help->text().isEmpty() && rows->topLevelItemCount()==0,"clearing selection retains the empty assignment region");
    for(auto button:page->findChildren<QPushButton *>())if(button->text()=="Update Current Profile"||button->text()=="Reset Key to Native")
        check(!button->isEnabled(),"Native profile remains protected");
}
}
