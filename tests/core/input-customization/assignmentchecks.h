// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/speededitorcustomization.h"
#include "assignmentrowfixture.h"
#include "modifieruichecks.h"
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
    auto assign=view.findChild<QPushButton *>("openGateSpeedEditorAssign");
    auto projection=dynamic_cast<DeviceCommandProjection *>(commands->model());
    const auto selectCommand=[&](int row){commands->setCurrentIndex(projection->mapFromSource(source.index(row,0,source.index(0,0))));};
    const auto control=[&](QString key){if(diagram->selectedKey()!=key)diagram->button(key)->click();};
    const auto savedGesture=[&](QString key,QString action){return owner->current()["controls"].toObject()[key].toObject()["gestures"].toObject()[action].toObject()["command"].toString();};
    control("cam_1");selectCommand(0);
    check(assign->isEnabled(),"selected native command and editable device gesture enable Assign");assign->click();
    check(savedGesture("cam_1","press")=="fixture.command.0" && assignmentChoice(&view,"press")->currentText()==labels[0],
        "Assign stores stable identity through real profile owner and displays authoritative label");
    selectAssignmentRow(&view,"double_press");selectCommand(1);assign->click();
    check(savedGesture("cam_1","double_press")=="fixture.command.1" && savedGesture("cam_1","press")=="fixture.command.0",
        "single and double assignments are independent");
    check(diagram->button("cam_1")->assignmentLabel()==labels[0] &&
        diagram->button("cam_1")->toolTip().contains("Single press: "+labels[0]) &&
        diagram->button("cam_1")->toolTip().contains("Double press: "+labels[1]) &&
        diagram->button("cam_1")->text().simplified()=="CAM 1",
        "keycap follows the mapped function while physical identity and full gesture tooltips remain available");
    for(const auto &key:{QString("shtl"),QString("scrl")}) {
        control(key);selectAssignmentRow(&view,"left");selectCommand(key=="shtl"?2:4);assign->click();
        selectAssignmentRow(&view,"right");selectCommand(key=="shtl"?3:5);assign->click();
    }
    check(savedGesture("shtl","left")=="fixture.command.2" && savedGesture("shtl","right")=="fixture.command.3" &&
        savedGesture("scrl","left")=="fixture.command.4" && savedGesture("scrl","right")=="fixture.command.5" &&
        !owner->current()["controls"].toObject().contains("jog"),"SHTL marker pair and SCRL edit pair preserve native JOG");
    check(diagram->button("shtl")->hasModeIndicator() && diagram->button("scrl")->hasModeIndicator() &&
        !diagram->button("cam_1")->hasModeIndicator() && diagram->button("shtl")->toolTip().contains(labels[2]) &&
        diagram->button("shtl")->toolTip().contains(labels[3]),"mode indicator and tooltip describe both directions without claiming live LED state");
    for(auto button:view.findChildren<QPushButton *>())if(button->text()=="Save")button->click();
    check(!owner->dirty(),"assembled Save commits command assignments");
    const auto expected=owner->current();
    control("cam_1");selectAssignmentRow(&view,"press");QApplication::processEvents();
    const auto geometry=diagram->geometry(),browserGeometry=browser->geometry();const auto minimum=view.minimumSizeHint();
    presets->setCurrentIndex(presets->findData("native"));QApplication::processEvents();
    check(!assign->isEnabled() && assignmentChoice(&view,"press")->currentData()=="native" && owner->current()["controls"].toObject().isEmpty(),
        "Native preset shows native assignments and cannot accept custom commands");
    check(diagram->button("cam_1")->assignmentLabel().isEmpty(),"Native restores original keycap legends");
    presets->setCurrentIndex(presets->findData(id));QApplication::processEvents();
    check(assignmentChoice(&view,"press")->currentText()==labels[0] && owner->current()==expected && diagram->geometry()==geometry &&
        browser->geometry()==browserGeometry && view.minimumSizeHint()==minimum,
        "return to custom preset restores assignment with stable layout");
    if(const auto path=qEnvironmentVariable("OPENGATE_ASSIGNMENT_SNAPSHOT");!path.isEmpty())
        check(view.grab().save(path),"mapped keycap preview is captured for visual review");
    filter->setCurrentIndex(1);check(projection->rowCount(projection->index(0,0))==6,"Assigned filter uses device mappings");
    filter->setCurrentIndex(2);check(projection->rowCount()==0,"Unassigned filter excludes device-bound commands");filter->setCurrentIndex(0);
    check(owner->exportProfile(exportPath).isEmpty(),"assigned custom preset exports");
    QProcess restart;restart.start(QCoreApplication::applicationFilePath(),{"--verify-saved-profile",path,
        QString::fromLatin1(QJsonDocument(expected).toJson().toBase64())});
    check(restart.waitForFinished(10000) && restart.exitStatus()==QProcess::NormalExit && restart.exitCode()==0,
        "separate process restores saved command IDs and selected custom profile");
    check(owner->rename("Original renamed").isEmpty() && owner->importProfile(exportPath).isEmpty() &&
        owner->current()["controls"]==expected["controls"],"import recovers exported command and wheel-mode assignments");
    modifierUiChecks(view,owner,selectCommand,dialogs,check);
    selectCommand(0);source.removeRow(0,source.index(0,0));
    check(browser->selectedCommand().isEmpty() && !assign->isEnabled(),"native row removal immediately invalidates assignment selection");
    QApplication::processEvents();
    check(savedGesture("cam_1","press")=="fixture.command.0","unavailable command remains preserved in profile");
    for(int row=0;row<group->rowCount();++row)check(group->child(row,1)->text()=="Native shortcut sentinel",
        "device edits never mutate native keyboard bindings");
    group->child(0)->setData(group->child(1)->data(Qt::UserRole+10),Qt::UserRole+10);
    QApplication::processEvents();selectCommand(0);
    check(!assign->isEnabled() && !filter->isEnabled(),"ambiguous command identities disable assignment and filters without losing profiles");
    source.clear();QApplication::processEvents();
    check(browser->selectedCommand().isEmpty() && !assign->isEnabled() && savedGesture("cam_1","press")=="fixture.command.0",
        "native model reset cannot assign stale IDs or erase device bindings");
}
}
