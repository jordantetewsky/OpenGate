// SPDX-License-Identifier: MIT
#pragma once
#include "assignmentrowfixture.h"
#include "../../../src/core/speededitorcustomization.h"
#include <QStandardItemModel>
#include <QProcess>

namespace OpenGateTest {
// Assembled context selection, assignment, reveal/clear/replace and persistence.
// Native ABI is covered by the separate context-record fixture.
template<class Check> void contextAssignmentChecks(const QString &directory,Check check) {
    using namespace Unbound;
    const auto path=directory+"/context-profile.json",exportPath=directory+"/context-export.json";
    auto owner=std::make_shared<SpeedEditorProfiles>(path);check(owner->create("Context profile").isEmpty(),"create context profile");
    QStandardItemModel native;native.setHorizontalHeaderLabels({"Command","Keystroke"});
    const QStringList ids{"viewZoomSubZoomOut","viewZoomSubZoomIn","EditTimeline.nudge","ColorNodegraph.adjust","editUndo"};
    const QStringList labels{"Zoom Out","Zoom In","Nudge One Frame Left","Adjust Node","Undo"};
    auto group=new QStandardItem("Commands");native.appendRow({group,new QStandardItem});
    for(int i=0;i<ids.size();++i) {auto item=new QStandardItem(labels[i]);item->setData(ids[i],Qt::UserRole);group->appendRow({item,new QStandardItem("Keyboard sentinel")});}
    const auto loader=[](QAbstractItemModel *model){
        NativeCommandIdentity::Snapshot snapshot;
        snapshot.scopes={{{},"Application"},{"EditTimeline","Edit Timeline"},{"ColorNodegraph","Color Nodes"},{"FusionWidget","Fusion Page"}};
        const auto parent=model->index(0,0);
        for(int row=0;row<model->rowCount(parent);++row) {
            const auto index=model->index(row,0,parent);const auto id=index.data(Qt::UserRole).toString();
            snapshot.ids.insert(index,id);
            snapshot.contexts.insert(id,row==2?snapshot.scopes[1]:row==3?snapshot.scopes[2]:snapshot.scopes[0]);
        }
        return snapshot;
    };
    SpeedEditorCustomization view(owner,nullptr,loader);view.setAttribute(Qt::WA_DontShowOnScreen);view.resize(1600,1200);
    auto browser=dynamic_cast<NativeCommandBrowser *>(view.findChild<QWidget *>("openGateDeviceCommandBrowser"));
    browser->bindModel(&native);view.show();QApplication::processEvents();
    auto diagram=dynamic_cast<SpeedEditorDiagram *>(view.findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto rows=assignmentRows(&view);auto context=view.findChild<QComboBox *>("openGateSpeedEditorPreviewContext");
    auto commands=view.findChild<QTreeView *>("openGateDeviceCommands");
    const auto command=[&](const QString &id){
        check(browser->revealCommand(id),"assigned native or supplemental command can be revealed");
        commands->clicked(commands->currentIndex());QApplication::processEvents();
    };
    const auto binding=[&](const QString &key,const QString &scope,const QString &gesture,const QString &modifier=QString()) {
        const auto control=SpeedEditorProfile::controlsForContext(owner->current()["controls"].toObject(),scope)[key].toObject();
        return (modifier.isEmpty()?control["gestures"].toObject():control["modifiers"].toObject()[modifier].toObject())[gesture].toObject();
    };
    diagram->button("smart_insrt")->click();QApplication::processEvents();
    check(rows->topLevelItemCount()==4 && rows->topLevelItem(1)->childCount()==5 && context->count()==5,
        "native context overview contains all five gesture rows under each context");
    chooseAssignment(&view,"press");command(ids[0]);
    check(binding("smart_insrt",{},"press")["command"]==ids[0],"Application assignment uses qualified identity without changing native model");
    chooseAssignment(&view,"hold");command(ids[2]);
    check(rows->selectedContext().isEmpty() && context->currentData().toString().isEmpty() &&
        binding("smart_insrt",{},"hold")["command"]==ids[2] && binding("smart_insrt","EditTimeline","hold").isEmpty(),
        "panel command retains native identity but cannot silently move an Application destination");
    context->setCurrentIndex(context->findData("EditTimeline"));QApplication::processEvents();
    check(rows->selectedContext()=="EditTimeline" && diagram->button("smart_insrt")->assignmentLabel()=="Zoom Out" &&
        assignmentChoice(&view,"press")->currentData()=="inherit" && assignmentCommand(&view,"press")->toolTip().contains("Inherited: Zoom Out"),
        "dropdown selects panel and preview shows clearly identified Application inheritance");
    chooseAssignment(&view,"press");command(ids[2]);
    check(binding("smart_insrt","EditTimeline","press")["command"]==ids[2] &&
        diagram->button("smart_insrt")->assignmentLabel()==labels[2],"panel assignment updates selected-context diagram face");
    rows->setCurrentItem(rows->topLevelItem(2));QApplication::processEvents();
    check(context->currentData()=="ColorNodegraph" && diagram->button("smart_insrt")->assignmentLabel()=="Zoom Out",
        "context row drives the same dropdown and preview selection");
    chooseAssignment(&view,"double_press");command(ids[3]);
    check(diagram->button("smart_insrt")->secondaryAssignmentLabel()==labels[3],"contextual double press updates front edge");
    chooseAssignment(&view,"hold");command(ids[2]);
    check(rows->selectedContext()=="ColorNodegraph" && binding("smart_insrt","ColorNodegraph","hold")["command"]==ids[2],
        "choosing a command from another panel preserves the explicitly selected mapping context");
    context->setCurrentIndex(context->findData("EditTimeline"));chooseAssignment(&view,"press");
    check(browser->selectedCommand()==ids[2] && browser->choosingCommand(),"click populated field reveals exact contextual command and permits replacement");
    command(ids[1]);
    check(binding("smart_insrt","EditTimeline","press")["command"]==ids[1],"replace existing assignment without removal");
    auto cell=assignmentCell(&view,"press");auto clear=cell->findChild<QToolButton *>("openGateSpeedEditorClearAssignment");
    clear->click();QApplication::processEvents();
    check(rows->selectedContext()=="EditTimeline" && rows->selectedGesture()=="press" &&
        binding("smart_insrt","EditTimeline","press")["unassigned"]==true && browser->choosingCommand(),
        "clear keeps context gesture and immediate assignment target without reopening");
    command(ids[0]);check(binding("smart_insrt","EditTimeline","press")["command"]==ids[0],"immediate reassignment after clear succeeds");
    auto kind=assignmentChoice(&view,"press");kind->setCurrentIndex(kind->findData("native"));QApplication::processEvents();
    check(binding("smart_insrt","EditTimeline","press")["native"]==true &&
        assignmentCommand(&view,"press")->toolTip().contains("Smart Insert") && kind->currentData()=="native",
        "reset shows actual native function and explicit native override rather than inherited custom function");
    chooseAssignment(&view,"press");check(browser->selectedCommand()=="speed-editor.native.smart-insert","native function click reveals Speed Editor category");
    browser->cancelChoosing();browser->choiceCanceled();
    context->setCurrentIndex(context->findData(QString()));
    browser->revealCommand(ids[0]);chooseAssignment(&view,"double_press");
    check(browser->selectedCommand()==ids[0],"unknown secondary gesture does not falsely reveal primary native operation");
    browser->cancelChoosing();diagram->button("esc")->click();chooseAssignment(&view,"double_press");
    check(browser->selectedCommand()=="editUndo" && assignmentCommand(&view,"double_press")->toolTip().contains("Undo"),
        "native secondary field displays and reveals the actual Undo command");
    browser->cancelChoosing();diagram->button("smart_insrt")->click();
    kind=assignmentChoice(&view,"press");kind->setCurrentIndex(kind->findData("disabled"));
    context->setCurrentIndex(context->findData("ColorNodegraph"));browser->revealCommand(ids[1]);chooseAssignment(&view,"press");
    check(browser->selectedCommand()==ids[1],"inherited disabled action does not reveal a native fallback");
    check(assignmentCommand(&view,"press")->toolTip().contains("Inherited: Disabled"),"inherited disabled action retains its field description");
    browser->cancelChoosing();context->setCurrentIndex(context->findData(QString()));
    kind=assignmentChoice(&view,"press");kind->setCurrentIndex(kind->findData("native"));
    context->setCurrentIndex(context->findData("EditTimeline"));
    kind=assignmentChoice(&view,"double_press");kind->setCurrentIndex(kind->findData("disabled"));QApplication::processEvents();
    check(diagram->button("smart_insrt")->secondaryAssignmentLabel()=="Disabled","disabled contextual gesture updates front label");
    diagram->button("cut")->click();auto behavior=view.findChild<QComboBox *>("openGateSpeedEditorBehaviorPreview");
    behavior->setCurrentIndex(behavior->findData("modifier"));QApplication::processEvents();
    check(rows->isHidden(),"modifier hides assignment table");
    diagram->button("shtl")->click();context->setCurrentIndex(context->findData("EditTimeline"));QApplication::processEvents();
    chooseAssignment(&view,"left");command(ids[0]);chooseAssignment(&view,"right");command(ids[1]);
    chooseAssignment(&view,"left","cut");command(ids[2]);
    check(binding("shtl","EditTimeline","left")["command"]==ids[0] &&
        binding("shtl","EditTimeline","right")["command"]==ids[1] &&
        binding("shtl","EditTimeline","left","cut")["command"]==ids[2],
        "both wheel directions and modifier alternative persist independently inside panel context");
    context->setCurrentIndex(context->findData("ColorNodegraph"));
    check(owner->current()["controls"].toObject()["cut"].toObject()["behavior"]=="modifier" &&
        assignmentChoice(&view,"left","cut"),"modifier role applies across contexts while its assignments remain contextual");
    check(owner->save().isEmpty() && owner->exportProfile(exportPath).isEmpty(),"context and modifier profile saves and exports");
    const auto expected=owner->current();const auto active=owner->activeId();
    check(owner->select("native").isEmpty() && owner->select(active).isEmpty() && owner->current()==expected,"Native/custom switching retains every context");
    QProcess restart;restart.start(QCoreApplication::applicationFilePath(),{"--verify-saved-profile",path,QString::fromLatin1(QJsonDocument(expected).toJson().toBase64())});
    check(restart.waitForFinished(10000) && restart.exitCode()==0,"separate process restores context profile exactly");
    check(owner->rename("Original contexts").isEmpty() && owner->importProfile(exportPath).isEmpty() &&
        owner->current()["controls"]==expected["controls"],"import restores contexts, modifier layers and wheel directions");
    QFile saved(path);saved.open(QIODevice::ReadOnly);
    check(QJsonDocument::fromJson(saved.readAll()).object()["version"]==3 &&
        !QDir(directory).entryList({"context-profile.json.version-1-*"},QDir::Files).isEmpty(),
        "context schema upgrade preserves exact pre-upgrade format checkpoint");
    for(int i=0;i<group->rowCount();++i)check(group->child(i,1)->text()=="Keyboard sentinel","native keyboard assignments never changed by device flow");
    if(const auto image=qEnvironmentVariable("OPENGATE_CONTEXT_ASSIGNMENT_SNAPSHOT");!image.isEmpty()) {
        context->setCurrentIndex(context->findData("EditTimeline"));QApplication::processEvents();
        check(view.grab().save(image),"context assignment view rendered for inspection");
    }
}
}
