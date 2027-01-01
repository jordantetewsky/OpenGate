// SPDX-License-Identifier: MIT
#pragma once
#include "profileeditfooter.h"
#include "speededitordiagram.h"
#include "nativecommandbrowser.h"
#include "speededitorprofilecontrols.h"
#include "speededitorassignmentpreview.h"
#include "speededitorchordsurface.h"
#include "speededitorassignmentrows.h"
#include "speededitorbehaviorcontrols.h"
#include "speededitordialcommands.h"
#include "trackpadgesturebindings.h"
#include <QPushButton>

namespace Unbound {
// Coordinates the device tab's focused presentation components and one profile
// owner. No gesture interpreter, private ABI handling or persistence implementation.
class SpeedEditorCustomization : public QWidget {
public:
    using RuntimeStatus=std::function<QString(const QString &)>;
    explicit SpeedEditorCustomization(std::shared_ptr<SpeedEditorProfiles> profiles,QWidget *owner=nullptr,
        NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot,RuntimeStatus runtimeStatus={})
        :QWidget(owner),profileOwner(std::move(profiles)),runtimeStatus(std::move(runtimeStatus)) {
        setObjectName("openGateSpeedEditorCustomization");
        auto outer=new QVBoxLayout(this);outer->setContentsMargins(20,12,20,16);
        auto layout=ProfileEditFooter::scrollBody(this,outer);layout->setContentsMargins(0,0,0,0);
        auto header=new QHBoxLayout;
        header->addWidget(new QLabel("Speed Editor Customization",this));
        auto *chordButton=new QPushButton(tr("Chords"),this);
        chordButton->setCheckable(true);
        chordButton->setObjectName("openGateSpeedEditorChordsButton");
        chordButton->setStyleSheet("QPushButton:checked { color: #ffd141; }");
        header->addWidget(chordButton);
        header->addStretch();header->addWidget(new QLabel("Context",this));
        contextChoice=new QComboBox(this);contextChoice->setObjectName("openGateSpeedEditorPreviewContext");
        contextChoice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);contextChoice->setMinimumContentsLength(18);
        contextChoice->setToolTip("Choose the page or panel whose assignments are shown below.");header->addWidget(contextChoice);
        profileControls=new SpeedEditorProfileControls(profileOwner,this);header->addWidget(profileControls);layout->addLayout(header);
        auto splitter=new QSplitter(Qt::Vertical,this);
        splitter->setObjectName("openGateSpeedEditorDivider");splitter->setProperty("openGatePersistSplitter",true);
        splitter->setHandleWidth(7);splitter->setChildrenCollapsible(false);
        splitter->setStyleSheet("QSplitter#openGateSpeedEditorDivider::handle:vertical { background: #33353a; border-top: 1px solid #45474b; border-bottom: 1px solid #202125; }"
                               "QSplitter#openGateSpeedEditorDivider::handle:vertical:hover { background: #505258; }");
        layout->addWidget(splitter,1);auto *diagramContainer=new QWidget(splitter);auto *diagramLayout=new QVBoxLayout(diagramContainer);diagramLayout->setContentsMargins(0,0,0,8);diagram=new SpeedEditorDiagram(diagramContainer);diagramLayout->addWidget(diagram);
        auto lowerContent=new QWidget(splitter);auto lower=new QHBoxLayout(lowerContent);lower->setContentsMargins(0,0,0,0);
        auto selectedBox=new QWidget(lowerContent);auto details=new QVBoxLayout(selectedBox);
        behaviorControls=new SpeedEditorBehaviorControls(selectedBox);details->addWidget(behaviorControls);
        rows=new SpeedEditorAssignmentRows(selectedBox);details->addWidget(rows,1);
        reset=new QPushButton("Reset Key to Native",selectedBox);details->addWidget(reset);
        notice=new QLabel(selectedBox);notice->setWordWrap(true);details->addWidget(notice);
        lower->addWidget(selectedBox,2);
        auto directions=TrackpadGestureBindings::verticalDragCommands();
        directions+=SpeedEditorDialCommands::additions();
        browser=new NativeCommandBrowser(lowerContent,std::move(loader),directions);lower->addWidget(browser,3);
        chords=new SpeedEditorChordSurface(*diagram,*browser,*profileOwner,selectedBox);
        details->insertWidget(0,chords,1);
        chords->report=[this](const QString &error){profileControls->report(error);};
        connect(chordButton,&QPushButton::toggled,this,[this](bool enabled){
            chords->toggle(enabled);
            refresh();
        });
        splitter->setStretchFactor(0,0);splitter->setStretchFactor(1,1);
        splitter->handle(1)->setToolTip("Drag to resize the Speed Editor diagram. This divider position is remembered.");
        footer=new ProfileEditFooter(this);outer->addWidget(footer);save=footer->save;
        const auto apply=[this]{const auto error=profileOwner->save();profileControls->report(error);return error.isEmpty();};
        const auto discard=[this]{const auto error=profileOwner->discard();profileControls->report(error);return error.isEmpty();};
        const auto copy=[this]{return profileControls->saveAs();};
        resolvePending=[this,apply,discard,copy]{return footer->resolve(profileOwner->dirty(),apply,copy,discard);};
        profileControls->beforeChange=resolvePending;
        connect(footer->close,&QPushButton::clicked,this,[this]{if(closeRequested)closeRequested();});
        connect(save,&QPushButton::clicked,this,[apply]{apply();});
        connect(footer->discard,&QPushButton::clicked,this,[discard]{discard();});
        connect(footer->saveAs,&QPushButton::clicked,this,[copy]{copy();});
        connect(reset,&QPushButton::clicked,this,[this]{
            if(behaviorControls->confirmReset())profileControls->report(profileOwner->resetKey(diagram->selectedKey()));
        });
        browser->catalogChanged=[this]{refreshRows();refreshDiagram();chords->refresh();};
        rows->selectionUpdated=[this]{
            const QSignalBlocker block(contextChoice);contextChoice->setCurrentIndex(contextChoice->findData(rows->selectedContext()));
            browser->cancelChoosing();refreshDiagram();
        };
        connect(contextChoice,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{rows->selectContext(contextChoice->currentData().toString());});
        browser->assignRequested=[this]{assignCommand();};
        browser->setRemoveAssignment([this](const QString &id,const QString &label){
            if(!profileOwner->writable())return;
            for(const auto &reference:speedEditorAssignmentReferences(profileOwner->current())) {
                if(reference.command==id && reference.label==label) {
                    if(!reference.chord.isEmpty()) {
                        profileControls->report(profileOwner->assignChord(reference.chord,{}));
                        return;
                    }
                    profileControls->report(profileOwner->assign(reference.key,reference.gesture,{{"unassigned",true}},reference.modifier,reference.context));return;
                }
            }
        });
        rows->chooseCommandRequested=[this]{
            auto target=speedEditorControlName(diagram->selectedKey())+" · "+SpeedEditorProfile::gestureLabel(rows->selectedGesture());
            if(!rows->selectedModifier().isEmpty())target+=" · while "+speedEditorControlName(rows->selectedModifier())+" held";
            browser->chooseFor(target+" · "+rows->selectedLabel(),false);
            if(!browser->assignmentAvailable())refreshRows();
        };
        rows->revealRequested=[this](const QString &key,const QString &gesture,const QString &modifier){
            const auto control=editingControls()[key].toObject();
            const auto bindings=modifier.isEmpty()?control["gestures"].toObject():control["modifiers"].toObject()[modifier].toObject();
            auto assignment=bindings[gesture].toObject();auto id=assignment.value("command").toString();
            if(id.isEmpty() && assignment.isEmpty()) {
                const auto effective=SpeedEditorProfile::previewControls(profileOwner->current()["controls"].toObject(),rows->selectedContext())[key].toObject();
                auto inherited=effective["gestures"].toObject()[gesture].toObject();
                const auto layer=effective["modifiers"].toObject()[modifier].toObject();
                if(!modifier.isEmpty() && layer.contains(gesture))inherited=layer[gesture].toObject();
                assignment=inherited;id=assignment.value("command").toString();
            }
            if(id.isEmpty() && assignment.value("disabled")!=true && assignment.value("unassigned")!=true)
                id=SpeedEditorNativeCommands::nativeCommandId(key,gesture);
            browser->revealCommand(id);
        };
        browser->choiceCanceled=[this]{refreshRows();};
        rows->editRequested=[this](const QString &gesture,const QString &modifier,const QJsonObject &value){
            profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture,value,modifier,rows->selectedContext()));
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
        rows->revealRequested={};rows->selectionUpdated={};rows->chooseCommandRequested={};rows->editRequested={};behaviorControls->behaviorRequested={};
    }
    void selectProfile(const QString &id){profileControls->selectProfile(id);}
    bool bindNativeCommands(QWidget *editor) {return browser->bind(editor);}
    std::function<void()> closeRequested;
    std::function<bool()> resolvePending;
private:
    SpeedEditorDiagram *diagram;
    SpeedEditorChordSurface *chords;
    NativeCommandBrowser *browser;
    std::shared_ptr<SpeedEditorProfiles> profileOwner;
    RuntimeStatus runtimeStatus;
    SpeedEditorProfileControls *profileControls;
    SpeedEditorBehaviorControls *behaviorControls;
    SpeedEditorAssignmentRows *rows;
    QComboBox *contextChoice;
    QPushButton *save,*reset;
    ProfileEditFooter *footer;
    QLabel *notice;
    void refresh() {
        const auto controls=profileOwner->current()["controls"].toObject();
        behaviorControls->showControl(diagram->selectedKey(),controls,profileOwner->writable(),profileOwner->error().isEmpty());
        refreshRows();footer->refresh(profileOwner->dirty(),profileOwner->writable(),profileOwner->current()["name"].toString());
        footer->saveAs->setEnabled(profileOwner->error().isEmpty());
        reset->setEnabled(profileOwner->writable() && controls.contains(diagram->selectedKey()));
        browser->setProfile(profileOwner->current());refreshDiagram();
        const bool editingChords=chords->enabledMode();
        behaviorControls->setVisible(!editingChords);
        reset->setVisible(!editingChords);
        contextChoice->setEnabled(!editingChords);
        if(editingChords)chords->refresh();
        const auto runtime=runtimeStatus?runtimeStatus(diagram->selectedKey()):QString("Hardware remapping is not active.");
        notice->setText(profileOwner->error().isEmpty()?
            (profileOwner->dirty()?QString("Save to apply these edits. "):QString())+runtime:profileOwner->error());
    }
    QJsonObject editingControls() const {
        return SpeedEditorProfile::controlsForContext(profileOwner->current()["controls"].toObject(),rows->selectedContext());
    }
    void refreshRows() {
        browser->cancelChoosing();
        rows->showAssignments(diagram->selectedKey(),behaviorControls->behavior(),profileOwner->current()["controls"].toObject(),
            profileOwner->writable(),[this](const QString &id){return browser->commandLabel(id);},browser->contexts());
        const QSignalBlocker block(contextChoice);contextChoice->clear();
        for(int i=0;i<rows->topLevelItemCount();++i) {
            const auto row=rows->topLevelItem(i);contextChoice->addItem(row->text(0),row->data(0,Qt::UserRole+2));
        }
        if(!contextChoice->count())contextChoice->addItem("Application",QString());
        contextChoice->setCurrentIndex(contextChoice->findData(rows->selectedContext()));
        auto policy=rows->sizePolicy();policy.setRetainSizeWhenHidden(true);rows->setSizePolicy(policy);
        rows->setVisible(!chords->enabledMode() && !diagram->selectedKey().isEmpty() && behaviorControls->behavior()!="modifier");
    }
    void assignCommand() {
        if(chords->enabledMode()) {
            if(!browser->selectedCommand().isEmpty())chords->assign(browser->selectedCommand());
            return;
        }
        if(!profileOwner->writable() || diagram->selectedKey().isEmpty() || rows->selectedGesture().isEmpty() || browser->selectedCommand().isEmpty())return;
        const auto command=browser->selectedCommand(),gesture=rows->selectedGesture(),modifier=rows->selectedModifier();
        const auto key=diagram->selectedKey();
        if(SpeedEditorDialCommands::speedCommand(command) && gesture!="press" && gesture!="double_press" && gesture!="hold") {
            profileControls->report("Choose a single press, double press or hold to cycle speed.");
            return;
        }
        if(command==SpeedEditorDialCommands::zoomBoth && gesture!="hold") {
            profileControls->report("Select Hold for Timeline Zoom. Turn right to zoom in and left to zoom out.");
            return;
        }
        if(command!=SpeedEditorDialCommands::zoomBoth && !SpeedEditorDialCommands::edit(command) &&
           SpeedEditorDialCommands::contains(command) &&
           gesture!="left" && gesture!="right" && gesture!="hold_left" && gesture!="hold_right") {
            profileControls->report("Choose a dial direction or Hold + dial direction for this command.");
            return;
        }
        if(const auto native=SpeedEditorNativeCommands::find(command);native && !SpeedEditorNativeCommands::accepts(command,gesture)) {
            QStringList supported;for(const auto &value:native->supportedGestures)supported.append(SpeedEditorProfile::gestureLabel(value));
            profileControls->report(native->name+" can be assigned to "+supported.join(" or ")+". Select that gesture to assign it.");return;
        }
        // A panel-native command retains its native scope, just as in the
        // keyboard editor. General application commands can be scoped explicitly.
        const auto scope=browser->commandContext(command);
        if(!scope.id.isEmpty())rows->selectContext(scope.id);
        profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture,
            {{"command",command}},modifier,rows->selectedContext()));
    }
    void refreshDiagram() {
        auto preview=profileOwner->current();preview["controls"]=SpeedEditorProfile::previewControls(preview["controls"].toObject(),rows->selectedContext());
        SpeedEditorAssignmentPreview::apply(diagram,preview,[this](const QString &id){return browser->commandLabel(id);});
        for(const auto &key:diagram->keyIds())diagram->button(key)->setToolTip(rows->selectedLabel()+"\n"+diagram->button(key)->toolTip());
    }
};
}
