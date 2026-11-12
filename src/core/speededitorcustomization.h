// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "nativecommandbrowser.h"
#include "speededitorprofilecontrols.h"
#include "speededitorassignmentpreview.h"
#include "speededitorassignmentrows.h"
#include "speededitorbehaviorcontrols.h"
#include <QPushButton>

namespace Unbound {
// Coordinates the device tab's focused presentation components and one profile
// owner. No gesture interpreter, private ABI handling or persistence implementation.
class SpeedEditorCustomization : public QWidget {
public:
    explicit SpeedEditorCustomization(std::shared_ptr<SpeedEditorProfiles> profiles,QWidget *owner=nullptr,
        NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot)
        :QWidget(owner),profileOwner(std::move(profiles)) {
        setObjectName("openGateSpeedEditorCustomization");
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(20,12,20,16);
        auto header=new QHBoxLayout;
        header->addWidget(new QLabel("Speed Editor Customization",this));header->addStretch();
        profileControls=new SpeedEditorProfileControls(profileOwner,this);header->addWidget(profileControls);layout->addLayout(header);
        auto splitter=new QSplitter(Qt::Vertical,this);
        splitter->setObjectName("openGateSpeedEditorDivider");splitter->setProperty("openGatePersistSplitter",true);
        splitter->setHandleWidth(7);splitter->setChildrenCollapsible(false);
        splitter->setStyleSheet("QSplitter#openGateSpeedEditorDivider::handle:vertical { background: #33353a; border-top: 1px solid #45474b; border-bottom: 1px solid #202125; }"
                               "QSplitter#openGateSpeedEditorDivider::handle:vertical:hover { background: #505258; }");
        layout->addWidget(splitter,1);diagram=new SpeedEditorDiagram(splitter);
        auto lowerContent=new QWidget(splitter);auto lower=new QHBoxLayout(lowerContent);lower->setContentsMargins(0,0,0,0);
        auto selectedBox=new QWidget(lowerContent);auto details=new QVBoxLayout(selectedBox);
        behaviorControls=new SpeedEditorBehaviorControls(selectedBox);details->addWidget(behaviorControls);
        rows=new SpeedEditorAssignmentRows(selectedBox);details->addWidget(rows,1);
        reset=new QPushButton("Reset Key to Native",selectedBox);details->addWidget(reset);
        notice=new QLabel(selectedBox);notice->setWordWrap(true);details->addWidget(notice);
        lower->addWidget(selectedBox,2);
        browser=new NativeCommandBrowser(lowerContent,std::move(loader));lower->addWidget(browser,3);
        splitter->setStretchFactor(0,0);splitter->setStretchFactor(1,1);
        splitter->handle(1)->setToolTip("Drag to resize the Speed Editor diagram. This divider position is remembered.");
        auto footer=new QHBoxLayout;footer->addStretch();
        auto close=new QPushButton("Close",this);save=new QPushButton("Save",this);
        footer->addWidget(close);footer->addWidget(save);layout->addLayout(footer);
        connect(close,&QPushButton::clicked,this,[this]{if(closeRequested)closeRequested();});
        connect(save,&QPushButton::clicked,this,[this]{profileControls->report(profileOwner->save());});
        connect(reset,&QPushButton::clicked,this,[this]{
            if(behaviorControls->confirmReset())profileControls->report(profileOwner->resetKey(diagram->selectedKey()));
        });
        browser->catalogChanged=[this]{refreshRows();refreshDiagram();};
        browser->assignRequested=[this]{assignCommand();};
        rows->selectionUpdated=[this]{browser->cancelChoosing();};
        rows->chooseCommandRequested=[this]{
            auto target=speedEditorControlName(diagram->selectedKey())+" · "+SpeedEditorProfile::gestureLabel(rows->selectedGesture());
            if(!rows->selectedModifier().isEmpty())target+=" · while "+speedEditorControlName(rows->selectedModifier())+" held";
            browser->chooseFor(target);
            if(!browser->assignmentAvailable())refreshRows();
        };
        browser->choiceCanceled=[this]{refreshRows();};
        rows->editRequested=[this](const QString &gesture,const QString &modifier,const QJsonObject &value){
            profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture,value,modifier));
        };
        behaviorControls->behaviorRequested=[this](const QString &type){
            if(profileOwner->writable())profileControls->report(profileOwner->setBehavior(diagram->selectedKey(),type));
            else refreshRows();
        };
        profileControls->changed=[this]{refresh();};
        diagram->selected=[this](const QString &){refresh();};
        diagram->setSelectedKey("roll");refresh();
    }
    ~SpeedEditorCustomization() override {
        browser->assignRequested={};browser->catalogChanged={};browser->choiceCanceled={};
        rows->selectionUpdated={};rows->chooseCommandRequested={};rows->editRequested={};behaviorControls->behaviorRequested={};
    }
    bool bindNativeCommands(QWidget *editor) {return browser->bind(editor);}
    std::function<void()> closeRequested;
private:
    SpeedEditorDiagram *diagram;
    NativeCommandBrowser *browser;
    std::shared_ptr<SpeedEditorProfiles> profileOwner;
    SpeedEditorProfileControls *profileControls;
    SpeedEditorBehaviorControls *behaviorControls;
    SpeedEditorAssignmentRows *rows;
    QPushButton *save,*reset;
    QLabel *notice;
    void refresh() {
        const auto controls=profileOwner->current()["controls"].toObject();
        behaviorControls->showControl(diagram->selectedKey(),controls,profileOwner->writable(),profileOwner->error().isEmpty());
        refreshRows();save->setEnabled(profileOwner->writable() && profileOwner->dirty());
        reset->setEnabled(profileOwner->writable() && controls.contains(diagram->selectedKey()));
        browser->setProfile(profileOwner->current());refreshDiagram();
        notice->setText(profileOwner->error().isEmpty()?QString("Save commits your custom profile. Hardware remapping is not active."):profileOwner->error());
    }
    void refreshRows() {
        rows->showAssignments(diagram->selectedKey(),behaviorControls->behavior(),profileOwner->current()["controls"].toObject(),
            profileOwner->writable(),[this](const QString &id){return browser->commandLabel(id);});
        auto policy=rows->sizePolicy();policy.setRetainSizeWhenHidden(true);rows->setSizePolicy(policy);
        rows->setVisible(!diagram->selectedKey().isEmpty() && behaviorControls->behavior()!="modifier");
    }
    void assignCommand() {
        if(!profileOwner->writable() || diagram->selectedKey().isEmpty() || rows->selectedGesture().isEmpty() || browser->selectedCommand().isEmpty())return;
        profileControls->report(profileOwner->assign(diagram->selectedKey(),rows->selectedGesture(),
            {{"command",browser->selectedCommand()}},rows->selectedModifier()));
    }
    void refreshDiagram() {
        SpeedEditorAssignmentPreview::apply(diagram,profileOwner->current(),[this](const QString &id){return browser->commandLabel(id);});
    }
};
}
