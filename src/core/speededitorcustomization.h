// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "nativecommandbrowser.h"
#include "speededitorprofilecontrols.h"
#include "speededitorassignmentpreview.h"
#include <QComboBox>
#include <QMenu>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>

namespace Unbound {
// Device-tab presentation and assignment editing through one injected profile
// owner. It does not read hardware or dispatch native/custom commands.
class SpeedEditorCustomization : public QWidget {
public:
    explicit SpeedEditorCustomization(std::shared_ptr<SpeedEditorProfiles> profiles,QWidget *owner=nullptr,
        NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot)
        :QWidget(owner),profileOwner(std::move(profiles)) {
        setObjectName("openGateSpeedEditorCustomization");
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(20,12,20,16);
        auto header=new QHBoxLayout;
        auto title=new QLabel("Speed Editor Customization",this);header->addWidget(title);header->addStretch();
        profileControls=new SpeedEditorProfileControls(profileOwner,this);header->addWidget(profileControls);
        layout->addLayout(header);
        auto splitter=new QSplitter(Qt::Vertical,this);
        splitter->setObjectName("openGateSpeedEditorDivider");splitter->setProperty("openGatePersistSplitter",true);
        splitter->setHandleWidth(7);
        splitter->setStyleSheet("QSplitter#openGateSpeedEditorDivider::handle:vertical { background: #33353a; border-top: 1px solid #45474b; border-bottom: 1px solid #202125; }"
                               "QSplitter#openGateSpeedEditorDivider::handle:vertical:hover { background: #505258; }");
        splitter->setChildrenCollapsible(false);layout->addWidget(splitter,1);
        diagram=new SpeedEditorDiagram(splitter);
        auto lowerArea=new QScrollArea(splitter);lowerArea->setObjectName("openGateSpeedEditorDetailsScroll");
        lowerArea->setFrameShape(QFrame::NoFrame);lowerArea->setWidgetResizable(true);
        lowerArea->setMinimumHeight(qRound(fontMetrics().height()*10.));
        auto lowerContent=new QWidget;auto lower=new QHBoxLayout(lowerContent);
        lower->setContentsMargins(0,0,0,0);lowerArea->setWidget(lowerContent);lowerContent->setAutoFillBackground(false);
        splitter->setStretchFactor(0,0);splitter->setStretchFactor(1,1);
        splitter->handle(1)->setToolTip("Drag to resize the Speed Editor diagram. This divider position is remembered.");
        auto selectedBox=new QWidget(this);auto details=new QVBoxLayout(selectedBox);
        details->addWidget(new QLabel("Active Key",selectedBox));
        active=new QLabel(selectedBox);active->setObjectName("openGateSpeedEditorActiveKey");details->addWidget(active);
        details->addWidget(new QLabel("Button behavior",selectedBox));
        behavior=new QComboBox(selectedBox);behavior->addItems({"Button actions","Jogwheel mode"});
        behavior->setObjectName("openGateSpeedEditorBehaviorPreview");
        behavior->setEnabled(false);details->addWidget(behavior);
        modeHelp=new QLabel("Jog, Shuttle, and Scroll change how the wheel navigates the timeline. "
                            "A custom mode can control zoom, move between edits or markers, or adjust another directional value. "
                            "Press to activate it; the mode stays active after release until another mode is selected.",selectedBox);
        modeHelp->setObjectName("openGateSpeedEditorModeHelp");
        modeHelp->setWordWrap(true);
        gestureLabel=new QLabel("Gesture",selectedBox);details->addWidget(gestureLabel);
        gesture=new QComboBox(selectedBox);gesture->setObjectName("openGateSpeedEditorGesturePreview");
        gesture->setEnabled(false);details->addWidget(gesture);
        assignmentLabel=new QLabel("Assignment",selectedBox);details->addWidget(assignmentLabel);
        assignment=new QComboBox(selectedBox);assignment->setObjectName("openGateSpeedEditorAssignmentPreview");
        assignment->addItem("Native — preserve Resolve's behavior","native");
        assignment->setToolTip("Native applies independently to this gesture. Hardware remapping is not active.");
        details->addWidget(assignment);
        assign=new QPushButton("Assign Selected Command",selectedBox);
        assign->setObjectName("openGateSpeedEditorAssign");details->addWidget(assign);
        reset=new QPushButton("Reset Key to Native",selectedBox);details->addWidget(reset);
        connect(reset,&QPushButton::clicked,this,[this]{profileControls->report(profileOwner->resetKey(diagram->selectedKey()));});
        details->addWidget(modeHelp);
        notice=new QLabel(selectedBox);notice->setWordWrap(true);
        details->addStretch();details->addWidget(notice);lower->addWidget(selectedBox,1);
        // Selection changes data and visibility, never the page's size contract.
        // Hidden fields retain their measured slots; explanation stays below the
        // assignment rows so those controls do not move when behavior changes.
        active->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        for(auto combo:{behavior,gesture,assignment}) {
            combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
            combo->setMinimumContentsLength(28);
            combo->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        }
        for(auto widget:QList<QWidget *>{modeHelp,gestureLabel,gesture,assignmentLabel,assignment}) {
            auto policy=widget->sizePolicy();policy.setRetainSizeWhenHidden(true);widget->setSizePolicy(policy);
        }
        browser=new NativeCommandBrowser(this,std::move(loader));lower->addWidget(browser,3);
        browser->selectionChanged=[this]{refreshAssignment();};
        browser->catalogChanged=[this]{refreshDiagram();};
        browser->assignRequested=[this]{assignCommand();};
        connect(assign,&QPushButton::clicked,this,[this]{assignCommand();});
        auto footer=new QHBoxLayout;footer->addStretch();
        auto close=new QPushButton("Close",this);save=new QPushButton("Save",this);
        footer->addWidget(close);footer->addWidget(save);layout->addLayout(footer);
        connect(close,&QPushButton::clicked,this,[this]{if(closeRequested)closeRequested();});
        connect(save,&QPushButton::clicked,this,[this]{profileControls->report(profileOwner->save());});
        connect(behavior,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{
            if(updating)return;
            const auto control=profileOwner->current()["controls"].toObject()[diagram->selectedKey()].toObject();
            if(!control["gestures"].toObject().isEmpty() && QMessageBox::question(this,"Change button behavior",
                "Changing behavior removes this key's existing gesture assignments. Continue?")!=QMessageBox::Yes){refresh();return;}
            if(profileOwner->writable())profileControls->report(profileOwner->setBehavior(diagram->selectedKey(),behavior->currentIndex()?"mode":"actions"));
            else refreshPreview();
        });
        connect(gesture,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{if(!updating)refreshAssignment();});
        connect(assignment,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){
            if(!updating && index==0 && profileOwner->writable())
                profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture->currentData().toString(),{}));
        });
        profileControls->changed=[this]{refresh();};
        diagram->selected=[this](const QString &key){select(key);};
        diagram->setSelectedKey("roll");select("roll");
    }
    ~SpeedEditorCustomization() override {browser->selectionChanged={};browser->assignRequested={};browser->catalogChanged={};}
    bool bindNativeCommands(QWidget *editor) {return browser->bind(editor);}
    std::function<void()> closeRequested;
private:
    SpeedEditorDiagram *diagram;
    NativeCommandBrowser *browser;
    std::shared_ptr<SpeedEditorProfiles> profileOwner;
    SpeedEditorProfileControls *profileControls;
    QComboBox *behavior,*gesture,*assignment;
    QPushButton *save,*reset,*assign;
    QLabel *notice;
    bool updating=false;
    QLabel *active,*modeHelp,*gestureLabel,*assignmentLabel;
    void select(const QString &key) {
        auto button=diagram->button(key);active->setText(button?button->text().simplified():QString("Select a button or the dial."));
        refresh();
    }
    void refresh() {
        updating=true;
        const auto key=diagram->selectedKey();
        const auto controls=profileOwner->current()["controls"].toObject();
        const auto type=controls[key].toObject()["behavior"].toString(SpeedEditorProfile::defaultBehavior(key));
        behavior->setCurrentIndex(type=="mode"?1:0);
        updating=false;refreshPreview();
        save->setEnabled(profileOwner->writable() && profileOwner->dirty());
        reset->setEnabled(profileOwner->writable() && controls.contains(key));
        browser->setProfile(profileOwner->current());
        refreshDiagram();
        notice->setText(!profileOwner->error().isEmpty()?profileOwner->error():
            QString("In a custom preset, select a key and gesture, choose a command, then click Assign Selected Command. ")+
            "Save commits the preset; pending edits are retained separately. Hardware remapping is not active.");
    }
    void refreshPreview() {
        updating=true;
        const auto previous=gesture->currentData();
        const auto key=diagram->selectedKey();
        const bool selected=!key.isEmpty(),dial=key=="dial";
        const bool mode=selected && !dial && behavior->currentIndex()==1;
        const bool action=selected && !dial && behavior->currentIndex()==0;
        // Native may be explored without writing it; only custom profiles save.
        behavior->setEnabled(selected && !dial && profileOwner->error().isEmpty());
        modeHelp->setVisible(mode);
        gesture->clear();
        if(dial||mode){gesture->addItem("Dial left","left");gesture->addItem("Dial right","right");}
        else if(action) {
            const auto ids=SpeedEditorProfile::gestures("actions");
            for(const auto &id:ids)gesture->addItem(SpeedEditorProfile::gestureLabel(id),id);
        }
        const int prior=gesture->findData(previous);if(prior>=0)gesture->setCurrentIndex(prior);
        gestureLabel->setText(dial||mode?"Dial direction":"Gesture");
        gestureLabel->setVisible(selected);gesture->setVisible(selected);gesture->setEnabled(selected);
        assignmentLabel->setVisible(selected);assignment->setVisible(selected);
        updating=false;refreshAssignment();
    }
    void refreshAssignment() {
        updating=true;assignment->clear();assignment->addItem("Native — preserve Resolve's behavior","native");
        const auto control=profileOwner->current()["controls"].toObject()[diagram->selectedKey()].toObject();
        const auto value=control["gestures"].toObject()[gesture->currentData().toString()].toObject();
        if(!value.isEmpty()) {
            const auto label=browser->commandLabel(value["command"].toString());
            assignment->addItem(label.isEmpty()?"Unavailable command: "+value["command"].toString():label,value["command"]);
            assignment->setCurrentIndex(1);
            assignment->setToolTip("Command: "+value["command"].toString()+". Target: "+value["target"].toString()+
                "; units: "+value["units"].toString()+". Hardware dispatch is disabled.");
        } else assignment->setToolTip("Native preserves Resolve's behavior for this gesture.");
        assignment->setEnabled(profileOwner->writable() && !diagram->selectedKey().isEmpty());
        assign->setEnabled(profileOwner->writable() && !diagram->selectedKey().isEmpty() &&
            !gesture->currentData().toString().isEmpty() && !browser->selectedCommand().isEmpty());
        updating=false;
    }
    void assignCommand() {
        const auto command=browser->selectedCommand();
        if(!profileOwner->writable() || diagram->selectedKey().isEmpty() || command.isEmpty())return;
        profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture->currentData().toString(),{{"command",command}}));
    }
    void refreshDiagram() {
        SpeedEditorAssignmentPreview::apply(diagram,profileOwner->current(),[this](const QString &id){return browser->commandLabel(id);});
    }
};
}
