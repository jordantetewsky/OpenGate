// SPDX-License-Identifier: MIT
#pragma once
#include "speededitordiagram.h"
#include "nativecommandbrowser.h"
#include "speededitorprofilecontrols.h"
#include "speededitorassignmentpreview.h"
#include "speededitorassignmentrows.h"
#include "speededitorbehaviorcontrols.h"
#include "speededitorcontextpreview.h"
#include <QPushButton>

namespace Unbound {
// Coordinates the device tab's focused presentation components and one profile
// owner. No gesture interpreter, private ABI handling or persistence implementation.
class SpeedEditorCustomization : public QWidget {
public:
    using RuntimeStatus=std::function<QString(const QString &)>;
    explicit SpeedEditorCustomization(std::shared_ptr<SpeedEditorProfiles> profiles,QWidget *owner=nullptr,
        NativeCommandCatalog::Loader loader=NativeCommandIdentity::snapshot,RuntimeStatus runtimeStatus={},
        NativeContextPreview::Provider contextProvider={})
        :QWidget(owner),profileOwner(std::move(profiles)),runtimeStatus(std::move(runtimeStatus)) {
        setObjectName("openGateSpeedEditorCustomization");
        auto layout=new QVBoxLayout(this);layout->setContentsMargins(20,12,20,16);
        auto header=new QHBoxLayout;
        header->addWidget(new QLabel("Speed Editor Customization",this));
        header->addStretch();header->addWidget(new QLabel("Context",this));
        contextChoice=new QComboBox(this);contextChoice->setObjectName("openGateSpeedEditorPreviewContext");
        contextChoice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);contextChoice->setMinimumContentsLength(18);
        header->addWidget(contextChoice);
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
        contextPreview=new SpeedEditorContextPreview(this,owner?owner:this,std::move(contextProvider));
        contextPreview->changed=[this]{applyPreviewContext();};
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
        browser->catalogChanged=[this]{
            // A label/catalog refresh must not cancel the user's pending target.
            // An unavailable catalog already cancels choosing in the browser.
            if(!browser->choosingCommand())refreshRows();
            refreshDiagram();
        };
        rows->selectionUpdated=[this]{
            if(synchronizingContext)return;
            if(rows->selectedContext()!=contextPreview->selected().id)
                contextPreview->chooseManual({rows->selectedContext(),rows->selectedLabel()});
            else {syncContextChoice();browser->cancelChoosing();refreshDiagram();}
        };
        connect(contextChoice,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){
            if(index<0)return;
            if(index==0)contextPreview->follow();
            else contextPreview->chooseManual({contextChoice->itemData(index).toString(),contextChoice->itemText(index)});
        });
        browser->assignRequested=[this]{assignCommand();};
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
                const auto effective=SpeedEditorProfile::previewControls(profileOwner->current()["controls"].toObject(),previewContext())[key].toObject();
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
            profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture,value,modifier,previewContext()));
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
        contextPreview->changed={};
        browser->assignRequested={};browser->catalogChanged={};browser->choiceCanceled={};
        rows->revealRequested={};rows->selectionUpdated={};rows->chooseCommandRequested={};rows->editRequested={};behaviorControls->behaviorRequested={};
    }
    bool bindNativeCommands(QWidget *editor) {return browser->bind(editor);}
    void seedNativeContext(const NativeContextPreview::Snapshot &snapshot) {contextPreview->seed(snapshot);}
    std::function<void()> closeRequested;
private:
    SpeedEditorDiagram *diagram;
    NativeCommandBrowser *browser;
    std::shared_ptr<SpeedEditorProfiles> profileOwner;
    RuntimeStatus runtimeStatus;
    SpeedEditorProfileControls *profileControls;
    SpeedEditorBehaviorControls *behaviorControls;
    SpeedEditorAssignmentRows *rows;
    QComboBox *contextChoice;
    SpeedEditorContextPreview *contextPreview;
    bool synchronizingContext=false;
    QPushButton *save,*reset;
    QLabel *notice;
    void refresh() {
        const auto controls=profileOwner->current()["controls"].toObject();
        behaviorControls->showControl(diagram->selectedKey(),controls,profileOwner->writable(),profileOwner->error().isEmpty());
        refreshRows();save->setEnabled(profileOwner->writable() && profileOwner->dirty());
        reset->setEnabled(profileOwner->writable() && controls.contains(diagram->selectedKey()));
        browser->setProfile(profileOwner->current());refreshDiagram();
        const auto runtime=runtimeStatus?runtimeStatus(diagram->selectedKey()):QString("Hardware remapping is not active.");
        notice->setText(profileOwner->error().isEmpty()?
            (profileOwner->dirty()?QString("Save to apply these edits. "):QString())+runtime:profileOwner->error());
    }
    QString previewContext() const {return contextPreview->selected().id;}
    QJsonObject editingControls() const {
        return SpeedEditorProfile::controlsForContext(profileOwner->current()["controls"].toObject(),previewContext());
    }
    QList<NativeCommandIdentity::Context> previewScopes() const {
        auto scopes=browser->contexts();QSet<QString> known;
        for(const auto &scope:scopes)known.insert(scope.id);
        if(!known.contains(QString())){scopes.prepend({{},"Application"});known.insert(QString());}
        const auto selected=contextPreview->selected();
        if(!known.contains(selected.id)){scopes.append(selected);known.insert(selected.id);}
        const auto stored=profileOwner->current()["controls"].toObject()[diagram->selectedKey()].toObject()["contexts"].toObject();
        for(auto it=stored.begin();it!=stored.end();++it)if(!known.contains(it.key()))scopes.append({it.key(),it.key()+" (unavailable)"});
        return scopes;
    }
    void syncContextChoice() {
        const QSignalBlocker block(contextChoice);contextChoice->clear();
        contextChoice->addItem(contextPreview->followLabel(),QVariant());
        contextChoice->setItemData(0,QVariant(contextPreview->available()?int(Qt::ItemIsSelectable|Qt::ItemIsEnabled):0),Qt::UserRole-1);
        for(const auto &scope:previewScopes())contextChoice->addItem(scope.label,scope.id);
        contextChoice->setToolTip(contextPreview->explanation());
        contextChoice->setCurrentIndex(contextPreview->following()?0:contextChoice->findData(contextPreview->selected().id));
    }
    void applyPreviewContext() {
        if(synchronizingContext)return;
        synchronizingContext=true;
        refreshRows();
        syncContextChoice();browser->cancelChoosing();refreshDiagram();
        synchronizingContext=false;
    }
    void refreshRows() {
        browser->cancelChoosing();
        rows->showAssignments(diagram->selectedKey(),behaviorControls->behavior(),profileOwner->current()["controls"].toObject(),
            profileOwner->writable(),[this](const QString &id){return browser->commandLabel(id);},previewScopes());
        const bool previous=synchronizingContext;synchronizingContext=true;
        if(rows->selectedContext()!=contextPreview->selected().id)rows->selectContext(contextPreview->selected().id);
        synchronizingContext=previous;
        syncContextChoice();
        auto policy=rows->sizePolicy();policy.setRetainSizeWhenHidden(true);rows->setSizePolicy(policy);
        rows->setVisible(!diagram->selectedKey().isEmpty() && behaviorControls->behavior()!="modifier");
    }
    void assignCommand() {
        if(!profileOwner->writable() || diagram->selectedKey().isEmpty() || rows->selectedGesture().isEmpty() || browser->selectedCommand().isEmpty())return;
        const auto command=browser->selectedCommand(),gesture=rows->selectedGesture(),modifier=rows->selectedModifier();
        if(const auto native=SpeedEditorNativeCommands::find(command);native && !SpeedEditorNativeCommands::accepts(command,gesture)) {
            QStringList supported;for(const auto &value:native->supportedGestures)supported.append(SpeedEditorProfile::gestureLabel(value));
            profileControls->report(native->name+" can be assigned to "+supported.join(" or ")+". Select that gesture to assign it.");return;
        }
        QJsonObject assignment{{"command",command}};
        if(gesture=="hold") {
            const auto local=editingControls()[diagram->selectedKey()].toObject();
            const auto values=modifier.isEmpty()?local["gestures"].toObject():local["modifiers"].toObject()[modifier].toObject();
            const auto previous=values[gesture].toObject();
            if(previous.contains("repeat_per_second"))assignment["repeat_per_second"]=previous["repeat_per_second"];
        }
        // Command identity includes its native execution context. The mapping's
        // destination remains the Application/panel row chosen by the user.
        const auto operationRows=SpeedEditorNativeCommands::operationRows(command,gesture);
        if(!operationRows.isEmpty())assignment.remove("repeat_per_second");
        profileControls->report(profileOwner->assign(diagram->selectedKey(),gesture,assignment,modifier,previewContext()));
    }
    void refreshDiagram() {
        auto preview=profileOwner->current();preview["controls"]=SpeedEditorProfile::previewControls(preview["controls"].toObject(),previewContext());
        SpeedEditorAssignmentPreview::apply(diagram,preview,[this](const QString &id){return browser->commandLabel(id);});
        for(const auto &key:diagram->keyIds())diagram->button(key)->setToolTip(contextPreview->selected().label+"\n"+diagram->button(key)->toolTip());
    }
};
}
