// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorcustomization.h"
#include "assignmentrowfixture.h"
#include "modifieruichecks.h"
#include "holdrepeatchecks.h"
#include "operationassignmentchecks.h"
#include <QProcess>
#include <QStandardItemModel>

namespace OpenGateTest {
// Exercises the assembled editing flow with a native-model stand-in. The platform
// identity reader has separate memory/ABI tests; this is not Resolve acceptance.
template<class Check> void speedEditorAssignmentChecks(const QString &path,const QString &exportPath,DialogFixture &dialogs,Check check) {
    using namespace Unbound;
    auto owner=std::make_shared<SpeedEditorProfiles>(path);
    check(owner->create("Command editing").isEmpty(),"assignment fixture creates custom preset");
    const auto id=owner->activeId();
    QStandardItemModel source;
    source.setHorizontalHeaderLabels({"Command","Keystroke"});
    auto group=new QStandardItem("Edit");source.appendRow({group,new QStandardItem});
    const QStringList labels{"Nudge Left","Nudge Right","Previous Marker","Next Marker","Previous Edit","Next Edit"};
    for(int i=0;i<labels.size();++i) {
        auto command=new QStandardItem(labels[i]);command->setData(QString("fixture.command.%1").arg(i),Qt::UserRole+10);
        group->appendRow({command,new QStandardItem("Native shortcut sentinel")});
    }
    const auto loader=[](QAbstractItemModel *model) {
        NativeCommandIdentity::Snapshot result;
        const auto group=model->index(0,0);
        for(int row=0;row<model->rowCount(group);++row) {
            const auto index=model->index(row,0,group);
            result.ids.insert(QPersistentModelIndex(index),index.data(Qt::UserRole+10).toString());
        }
        return result;
    };
    SpeedEditorCustomization view(owner,nullptr,loader);view.setAttribute(Qt::WA_DontShowOnScreen);
    auto browser=dynamic_cast<NativeCommandBrowser *>(view.findChild<QWidget *>("openGateDeviceCommandBrowser"));
    browser->bindModel(&source);view.resize(1300,1150);view.show();QApplication::processEvents();
    auto diagram=dynamic_cast<SpeedEditorDiagram *>(view.findChild<QWidget *>("openGateSpeedEditorDiagram"));
    auto commands=view.findChild<QTreeView *>("openGateDeviceCommands");
    auto presets=view.findChild<QComboBox *>("openGateSpeedEditorProfiles");
    auto filter=view.findChild<QComboBox *>("openGateDeviceCommandFilter");
    check(!view.findChild<QPushButton *>("openGateSpeedEditorAssign"),"no distant Assign button remains");
    auto projection=dynamic_cast<DeviceCommandProjection *>(commands->model());
    const auto selectCommand=[&](int row){const auto index=projection->mapFromSource(dynamic_cast<DeviceNativeCommandModel *>(projection->sourceModel())->mapFromSource(source.index(row,0,source.index(0,0))));commands->setCurrentIndex(index);commands->clicked(index);QApplication::processEvents();};
    const auto control=[&](QString key){if(diagram->selectedKey()!=key)diagram->button(key)->click();};
    const auto savedGesture=[&](QString key,QString action){return owner->current()["controls"].toObject()[key].toObject()["gestures"].toObject()[action].toObject()["command"].toString();};
    control("cam_1");
    const auto beforeChoosing=owner->current();
    auto single=assignmentChoice(&view,"press");
    check(single->count()==3 && single->findData("custom")>=0,"each row separates Native, Disabled and Custom from its command field");
    chooseAssignment(&view,"press");
    check(owner->current()==beforeChoosing && single->currentData()=="native" && browser->choosingCommand() &&
        assignmentCommand(&view,"press")->text().contains("Native"),
        "clicking the assignment starts picking without changing the stored native action");
    browser->cancelChoosing();browser->choiceCanceled();
    check(owner->current()==beforeChoosing && single->currentData()=="native","cancel restores the displayed assignment without profile changes");
    chooseAssignment(&view,"press");selectAssignmentRow(&view,"hold");
    check(single->currentData()=="native" && !browser->choosingCommand() && owner->current()==beforeChoosing,
        "changing target rows cancels pending Custom without a dangling apparent assignment");
    selectAssignmentRow(&view,"press");
    single->setCurrentIndex(single->findData("custom"));
    check(browser->choosingCommand(),"Custom selector also starts command picking");
    group->child(0)->setText("Nudge Left (updated)");
    for(int i=0;i<5;++i)QApplication::processEvents();
    check(browser->choosingCommand() && assignmentRows(&view)->selectedGesture()=="press",
        "catalog refresh while choosing preserves the pending gesture destination");
    group->child(0)->setText(labels[0]);
    for(int i=0;i<5;++i)QApplication::processEvents();
    check(single->parentWidget()->layout()->contentsMargins().top()>0 && single->parentWidget()->layout()->contentsMargins().bottom()>0,
        "assignment controls have visible vertical separation");
    selectCommand(0);
    check(savedGesture("cam_1","press")=="fixture.command.0" && assignmentDisplays(&view,"press",labels[0]) && assignmentChoice(&view,"press")->currentData()=="custom",
        "Assign stores stable identity through real profile owner and displays authoritative label");
    chooseAssignment(&view,"double_press");selectCommand(1);
    check(savedGesture("cam_1","double_press")=="fixture.command.1" && savedGesture("cam_1","press")=="fixture.command.0",
        "single and double assignments are independent");
    speedEditorHoldRepeatChecks(&view,owner,selectCommand,check);
    check(diagram->button("cam_1")->assignmentLabel()==labels[0] && diagram->button("cam_1")->secondaryAssignmentLabel()==labels[1] &&
        diagram->button("cam_1")->toolTip().contains("Single press: "+labels[0]) &&
        diagram->button("cam_1")->toolTip().contains("Double press: "+labels[1]) &&
        diagram->button("cam_1")->text().simplified()=="CAM 1",
        "keycap follows the mapped function while physical identity and full gesture tooltips remain available");
    const QString longName="Nudge Five Frames Left Without Moving Selected Clips";
    group->child(1)->setText(longName);for(int i=0;i<5;++i)QApplication::processEvents();
    check(diagram->button("cam_1")->secondaryAssignmentLabel()==longName &&
        diagram->button("cam_1")->toolTip().contains("Double press: "+longName),
        "long secondary commands retain their full hover text while renderer wraps and elides");
    if(const auto path=qEnvironmentVariable("OPENGATE_KEYCAP_TEXT_SNAPSHOT");!path.isEmpty())
        check(diagram->grab().save(path),"long secondary legend captured for visual review");
    group->child(1)->setText(labels[1]);for(int i=0;i<5;++i)QApplication::processEvents();
    for(const auto &key:{QString("shtl"),QString("scrl")}) {
        control(key);chooseAssignment(&view,"left");selectCommand(key=="shtl"?2:4);
        chooseAssignment(&view,"right");selectCommand(key=="shtl"?3:5);
    }
    check(savedGesture("shtl","left")=="fixture.command.2" && savedGesture("shtl","right")=="fixture.command.3" &&
        savedGesture("scrl","left")=="fixture.command.4" && savedGesture("scrl","right")=="fixture.command.5" &&
        !owner->current()["controls"].toObject().contains("jog"),"SHTL marker pair and SCRL edit pair preserve native JOG");
    check(diagram->button("shtl")->hasModeIndicator() && diagram->button("scrl")->hasModeIndicator() &&
        !diagram->button("cam_1")->hasModeIndicator() && diagram->button("shtl")->toolTip().contains(labels[2]) &&
        diagram->button("shtl")->toolTip().contains(labels[3]),"mode indicator and tooltip describe both directions without claiming live LED state");
    check(!diagram->button("shtl")->isModeActive() && !diagram->button("scrl")->isModeActive() &&
        diagram->button("shtl")->toolTip().contains("Outlined indicator"),"editing a mode assignment never lights an active-mode LED");
    operationAssignmentChecks(view,owner,path,check);
    for(auto button:view.findChildren<QPushButton *>())if(button->text()=="Save")button->click();
    check(!owner->dirty(),"assembled Save commits command assignments");
    const auto expected=owner->current();
    control("cam_1");selectAssignmentRow(&view,"press");QApplication::processEvents();
    const auto geometry=diagram->geometry(),browserGeometry=browser->geometry();const auto minimum=view.minimumSizeHint();
    presets->setCurrentIndex(presets->findData("native"));QApplication::processEvents();
    check(!assignmentChoice(&view,"press")->isEnabled() && assignmentChoice(&view,"press")->currentData()=="native" && owner->current()["controls"].toObject().isEmpty(),
        "Native preset shows native assignments and cannot accept custom commands");
    check(diagram->button("cam_1")->assignmentLabel().isEmpty(),"Native restores original keycap legends");
    presets->setCurrentIndex(presets->findData(id));QApplication::processEvents();
    check(assignmentDisplays(&view,"press",labels[0]) && assignmentChoice(&view,"press")->currentData()=="custom" && owner->current()==expected && diagram->geometry()==geometry &&
        browser->geometry()==browserGeometry && view.minimumSizeHint()==minimum,
        "return to custom preset restores assignment with stable layout");
    if(const auto path=qEnvironmentVariable("OPENGATE_ASSIGNMENT_SNAPSHOT");!path.isEmpty())
        check(view.grab().save(path),"mapped keycap preview is captured for visual review");
    filter->setCurrentIndex(1);check(projection->rowCount(projection->index(0,0))==6,"Assigned filter uses device mappings");
    filter->setCurrentIndex(2);check(projection->rowCount()==1 && projection->index(0,0).data()=="Speed Editor","Unassigned filter excludes device-bound commands and keeps unassigned native operations");filter->setCurrentIndex(0);
    check(owner->exportProfile(exportPath).isEmpty(),"assigned custom preset exports");
    QProcess restart;restart.start(QCoreApplication::applicationFilePath(),{"--verify-saved-profile",path,
        QString::fromLatin1(QJsonDocument(expected).toJson().toBase64())});
    check(restart.waitForFinished(10000) && restart.exitStatus()==QProcess::NormalExit && restart.exitCode()==0,
        "separate process restores saved command IDs and selected custom profile");
    check(owner->rename("Original renamed").isEmpty() && owner->importProfile(exportPath).isEmpty() &&
        owner->current()["controls"]==expected["controls"],"import recovers exported command and wheel-mode assignments");
    modifierUiChecks(view,owner,selectCommand,dialogs,check);
    selectCommand(0);source.removeRow(0,source.index(0,0));
    check(browser->selectedCommand().isEmpty() && !browser->choosingCommand(),"native row removal immediately invalidates assignment selection");
    QApplication::processEvents();
    check(savedGesture("cam_1","press")=="fixture.command.0","unavailable command remains preserved in profile");
    for(int row=0;row<group->rowCount();++row)check(group->child(row,1)->text()=="Native shortcut sentinel",
        "device edits never mutate native keyboard bindings");
    group->child(0)->setData(group->child(1)->data(Qt::UserRole+10),Qt::UserRole+10);
    QApplication::processEvents();selectCommand(0);
    check(!browser->assignmentAvailable() && !filter->isEnabled(),"ambiguous command identities disable assignment and filters without losing profiles");
    source.clear();QApplication::processEvents();
    check(browser->selectedCommand().isEmpty() && !browser->choosingCommand() && savedGesture("cam_1","press")=="fixture.command.0",
        "native model reset cannot assign stale IDs or erase device bindings");
}
}
