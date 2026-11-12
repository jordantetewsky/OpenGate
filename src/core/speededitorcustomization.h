// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "nativecommandbrowser.h"
#include "speededitorprofilecontrols.h"
#include <QComboBox>
#include <QMenu>
#include <QPushButton>
#include <QToolButton>

namespace Unbound {
// Device-tab presentation and assignment editing through one injected profile
// owner. It does not read hardware or dispatch native/custom commands.
class SpeedEditorCustomization : public QWidget {
public:
    explicit SpeedEditorCustomization(std::shared_ptr<SpeedEditorProfiles> profiles,QWidget *owner=nullptr)
        :QWidget(owner),profileOwner(std::move(profiles)) {
        setObjectName("openGateSpeedEditorCustomization");
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(20,12,20,16);
        auto header=new QHBoxLayout;
        auto title=new QLabel("Speed Editor Customization",this);header->addWidget(title);header->addStretch();
        profileControls=new SpeedEditorProfileControls(profileOwner,this);header->addWidget(profileControls);
        layout->addLayout(header);
        diagram=new SpeedEditorDiagram(this);layout->addWidget(diagram,0,Qt::AlignHCenter);
        auto lower=new QHBoxLayout;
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
        modeHelp->setWordWrap(true);details->addWidget(modeHelp);
        gestureLabel=new QLabel("Gesture",selectedBox);details->addWidget(gestureLabel);
        gesture=new QComboBox(selectedBox);gesture->setObjectName("openGateSpeedEditorGesturePreview");
        gesture->setEnabled(false);details->addWidget(gesture);
        assignmentLabel=new QLabel("Assignment",selectedBox);details->addWidget(assignmentLabel);
        assignment=new QComboBox(selectedBox);assignment->setObjectName("openGateSpeedEditorAssignmentPreview");
        assignment->addItem("Native — preserve Resolve's behavior","native");
        assignment->setToolTip("Native applies independently to this gesture. Imported command identities remain preserved; hardware remapping is disabled.");
        details->addWidget(assignment);
        reset=new QPushButton("Reset Key to Native",selectedBox);details->addWidget(reset);
        connect(reset,&QPushButton::clicked,this,[this]{profileControls->report(profileOwner->resetKey(diagram->selectedKey()));});
        notice=new QLabel(selectedBox);notice->setWordWrap(true);
        details->addStretch();details->addWidget(notice);lower->addWidget(selectedBox,1);
        browser=new NativeCommandBrowser(this);lower->addWidget(browser,3);layout->addLayout(lower,1);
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
    bool bindNativeCommands(QWidget *editor) {return browser->bind(editor);}
    std::function<void()> closeRequested;
protected:
    void mousePressEvent(QMouseEvent *event) override {
        if(event->button()==Qt::LeftButton){diagram->clearSelection();event->accept();return;}
        QWidget::mousePressEvent(event);
    }
private:
    SpeedEditorDiagram *diagram;
    NativeCommandBrowser *browser;
    std::shared_ptr<SpeedEditorProfiles> profileOwner;
    SpeedEditorProfileControls *profileControls;
    QComboBox *behavior,*gesture,*assignment;
    QPushButton *save,*reset;
    QLabel *notice;
    bool updating=false;
    QLabel *active,*modeHelp,*gestureLabel,*assignmentLabel;
    void select(const QString &key) {
        auto button=diagram->button(key);active->setText(button?button->text():QString("Select a button or the dial."));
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
        notice->setText(!profileOwner->error().isEmpty()?profileOwner->error():
            QString("Profiles and pending edits are saved separately from keyboard presets. ")+
            "Assigning new commands and hardware remapping are not yet available. Imported assignments are preserved. "+
            (profileOwner->writable()?QString():QString("Create a custom preset to save changes.")));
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
            const QStringList labels{"Single press","Double press","Hold","Hold + dial left","Hold + dial right"};
            const auto ids=SpeedEditorProfile::gestures("actions");
            for(int i=0;i<ids.size();++i)gesture->addItem(labels[i],ids[i]);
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
            assignment->addItem("Unverified command: "+value["command"].toString(),value["command"]);
            assignment->setCurrentIndex(1);
            assignment->setToolTip("Preserved imported assignment. Target: "+value["target"].toString()+
                "; units: "+value["units"].toString()+". Hardware dispatch is disabled.");
        }
        assignment->setEnabled(profileOwner->writable() && !diagram->selectedKey().isEmpty());
        updating=false;
    }
};
}
