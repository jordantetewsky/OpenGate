// SPDX-License-Identifier: MIT
#include "../../../src/core/speededitorcustomization.h"
#include "../../../src/core/inputcustomizationpanel.h"
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QLineEdit>
#include <cstdio>
int main(int argc,char **argv) {
    QApplication app(argc,argv);int checks=0,failures=0;
    const auto check=[&](bool pass,const char *message){++checks;if(!pass){++failures;std::fprintf(stderr,"FAIL: %s\n",message);}};
    using namespace Unbound;
    QTemporaryDir directory;auto profiles=std::make_shared<SpeedEditorProfiles>(directory.path()+"/preview.json");
    profiles->create("Context preview");
    profiles->assign("smart_insrt","press",{{"command","zoomOut"}});
    profiles->assign("smart_insrt","press",{{"command","zoomIn"}},{},"EditTimeline");
    profiles->assign("smart_insrt","press",{{"command","adjust"}},{},"ColorNodegraph");
    profiles->save();const auto untouched=profiles->current();
    QStandardItemModel model;model.setHorizontalHeaderLabels({"Command","Keystroke"});
    auto root=new QStandardItem("Commands");model.appendRow({root,new QStandardItem});
    for(const auto &pair:QList<QPair<QString,QString>>{{"zoomOut","Zoom Out"},{"zoomIn","Zoom In"},{"adjust","Adjust Node"}}) {
        auto command=new QStandardItem(pair.second);command->setData(pair.first,Qt::UserRole);root->appendRow({command,new QStandardItem});
    }
    const auto loader=[](QAbstractItemModel *model) {
        NativeCommandIdentity::Snapshot out;out.scopes={{{},"Application"},{"EditTimeline","Timeline"},{"CutTimeline","Timeline"},{"ColorNodegraph","Color Nodes"}};
        const auto parent=model->index(0,0);
        for(int i=0;i<model->rowCount(parent);++i){const auto index=model->index(i,0,parent);out.ids.insert(index,index.data(Qt::UserRole).toString());}
        return out;
    };
    NativeContextPreview::Snapshot actual{{"EditTimeline","Timeline"},{}};int reads=0;
    std::function<void()> duringRead;
    const auto provider=[&]{++reads;const auto callback=duringRead;if(callback)callback();return actual;};
    QTabWidget tabs;tabs.setAttribute(Qt::WA_DontShowOnScreen);tabs.resize(1600,1100);
    auto native=new QWidget;auto nativeLayout=new QVBoxLayout(native);auto nativeField=new QLineEdit(native);nativeLayout->addWidget(nativeField);
    tabs.addTab(native,"Keyboard");
    auto view=new SpeedEditorCustomization(profiles,&tabs,loader,{},provider);tabs.addTab(view,"Speed Editor");
    view->seedNativeContext(actual);
    auto browser=dynamic_cast<NativeCommandBrowser *>(view->findChild<QWidget *>("openGateDeviceCommandBrowser"));browser->bindModel(&model);
    auto preview=dynamic_cast<SpeedEditorContextPreview *>(view->findChild<QObject *>("openGateSpeedEditorContextPreview"));
    auto rows=dynamic_cast<SpeedEditorAssignmentRows *>(view->findChild<QTreeWidget *>("openGateSpeedEditorAssignments"));
    auto choice=view->findChild<QComboBox *>("openGateSpeedEditorPreviewContext");
    auto diagram=dynamic_cast<SpeedEditorDiagram *>(view->findChild<QWidget *>("openGateSpeedEditorDiagram"));
    diagram->button("smart_insrt")->click();tabs.setCurrentWidget(view);tabs.show();QApplication::processEvents();
    check(preview && preview->following() && choice->currentIndex()==0 && rows->selectedContext()=="EditTimeline" &&
        diagram->button("smart_insrt")->assignmentLabel()=="Zoom In","seeded native context synchronizes live dropdown table and actual assigned diagram label");
    check(choice->findData("EditTimeline")!=choice->findData("CutTimeline"),"identical display labels remain distinct native context IDs");
    QApplication::setActiveWindow(&tabs);choice->setFocus();QApplication::processEvents();
    check(QApplication::focusWidget()==choice,"fixture gives assignment editor genuine Qt focus");
    actual={{"ColorNodegraph","Color Nodes"},{}};const auto beforeEditor=reads;preview->poll();
    check(reads==beforeEditor && rows->selectedContext()=="EditTimeline","editor focus retains last meaningful native panel instead of replacing preview context");
    QWidget workspace;workspace.setAttribute(Qt::WA_DontShowOnScreen);auto layout=new QVBoxLayout(&workspace);auto timeline=new QLineEdit(&workspace);layout->addWidget(timeline);workspace.show();
    QApplication::setActiveWindow(&workspace);timeline->setFocus();QApplication::processEvents();preview->poll();
    check(reads>beforeEditor && choice->currentIndex()==0 && rows->selectedContext()=="ColorNodegraph" &&
        diagram->button("smart_insrt")->assignmentLabel()=="Adjust Node","live workspace focus follows actual native identity and updates all preview surfaces");
    choice->setCurrentIndex(choice->findData("EditTimeline"));
    actual={{"CutTimeline","Timeline"},{}};const auto manualReads=reads;preview->poll();
    check(!preview->following() && reads==manualReads && rows->selectedContext()=="EditTimeline" &&
        diagram->button("smart_insrt")->assignmentLabel()=="Zoom In","manual dropdown pins preview and stops native polling without moving workspace focus");
    rows->selectContext("ColorNodegraph");
    check(choice->currentData()=="ColorNodegraph" && preview->selected().id=="ColorNodegraph" &&
        diagram->button("smart_insrt")->assignmentLabel()=="Adjust Node","assignment table context selection drives same manual dropdown and diagram");
    choice->setCurrentIndex(0);preview->poll();
    check(preview->following() && rows->selectedContext()=="CutTimeline" && diagram->button("smart_insrt")->assignmentLabel()=="Zoom Out",
        "returning to live follows new actual context and displays Application inheritance");
    actual={{},"native-context-unavailable"};preview->poll();
    check(preview->selected().id=="CutTimeline" && rows->selectedContext()=="CutTimeline" && choice->toolTip().contains("retains"),
        "unavailable native observation preserves last preview and explains paused follow state");
    tabs.setCurrentWidget(native);QApplication::setActiveWindow(&tabs);nativeField->setFocus();QApplication::processEvents();
    const auto hiddenReads=reads;actual={{"ColorNodegraph","Color Nodes"},{}};preview->poll();
    check(reads==hiddenReads && preview->selected().id=="CutTimeline","hidden device tab does not poll while native keyboard tab has focus");
    tabs.setCurrentWidget(view);QApplication::processEvents();choice->setFocus();preview->poll();
    check(reads==hiddenReads && preview->selected().id=="CutTimeline","returning into editor keeps last workspace context until workspace focus resumes");
    QApplication::setActiveWindow(&workspace);timeline->setFocus();QApplication::processEvents();preview->poll();
    check(preview->selected().id=="ColorNodegraph","live preview resumes after returning focus to workspace");
    actual={{"CutTimeline","Timeline"},{}};
    duringRead=[&]{duringRead={};preview->chooseManual({"EditTimeline","Timeline"});};preview->poll();
    check(!preview->following() && rows->selectedContext()=="EditTimeline" &&
        diagram->button("smart_insrt")->assignmentLabel()=="Zoom In",
        "manual selection during native observation wins over stale returned context");
    tabs.hide();const auto hidden=reads;preview->poll();check(reads==hidden,"hidden entire customization surface performs no live snapshot work");
    check(profiles->current()==untouched && !profiles->dirty(),"preview changes neither committed profile nor recoverable draft");
    profiles->setBehavior("cut","modifier");diagram->button("cut")->click();
    choice->setCurrentIndex(choice->findData("ColorNodegraph"));diagram->button("smart_insrt")->click();
    check(rows->selectedContext()=="ColorNodegraph" && diagram->button("smart_insrt")->assignmentLabel()=="Adjust Node",
        "context chosen while modifier assignment table is hidden survives selection of an action key");
    {
        QWidget page;NativeContextPreview::Snapshot focused{{"EditTimeline","Timeline"},{}};int captures=0;
        InputCustomizationPanel panel([&](QWidget *parent,QString &) {
            focused={{"KeyboardEditor","Keyboard Editor"},{}};auto dialog=new QDialog(parent);dialog->resize(900,600);return dialog;
        },profiles,{},[&]{++captures;return focused;});
        QString error;auto content=panel.ensure(&page,error);
        auto device=dynamic_cast<SpeedEditorCustomization *>(content?content->findChild<QWidget *>("openGateSpeedEditorCustomization"):nullptr);
        auto state=device?dynamic_cast<SpeedEditorContextPreview *>(device->findChild<QObject *>("openGateSpeedEditorContextPreview")):nullptr;
        check(error.isEmpty() && state && state->selected().id=="EditTimeline" && captures==1,
            "assembled panel captures meaningful context before native editor construction can replace focus");
    }
    std::printf("speed editor context preview: %d checks, %d failures\n",checks,failures);return failures?1:0;
}
