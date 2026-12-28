// SPDX-License-Identifier: MIT
#pragma once
#include "trackpadprofiledraft.h"
#include "trackpaddragkey.h"
#include "trackpaddragsummary.h"
#include "trackpadclipdragassignment.h"
#include "workspacepages.h"
#include "nativecommandbrowser.h"
#include "nativecommanddispatch.h"
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QTreeWidget>
#include <memory>

namespace Unbound {
// Owns the selected finger count, modifier layer, direction and panel context.
// The shared command browser provides command identities and the draft owns persistence.
class TrackpadGestureAssignmentWidget : public QWidget {
public:
    TrackpadGestureAssignmentWidget(std::shared_ptr<TrackpadProfileDraft> draft,QWidget *editor,QWidget *parent)
        :QWidget(parent),draft(std::move(draft)),editor(editor) {
        auto *layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);
        selector=new QWidget(this);auto *selectionLayout=new QVBoxLayout(selector);selectionLayout->setContentsMargins(0,0,0,0);
        fingers=new QComboBox(selector);fingers->setObjectName("trackpadAssignmentFingers");fingers->addItems({tr("Three fingers"),tr("Four fingers")});
        auto *fingerRow=new QHBoxLayout;fingerRow->addWidget(new QLabel(tr("Trackpad Movements"),selector));fingerRow->addWidget(fingers);fingerRow->addStretch();selectionLayout->addLayout(fingerRow);
        auto *diagram=new QWidget(selector);diagram->setMaximumWidth(1250);diagram->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);diagram->setMinimumWidth(760);
        auto *diagramRow=new QHBoxLayout(diagram);diagramRow->setContentsMargins(0,0,0,0);diagramRow->setSpacing(18);
        auto *modifierColumn=new QVBoxLayout;modifierColumn->setSpacing(9);diagramRow->addLayout(modifierColumn);
        plain=new QPushButton(tr("No modifier"),selector);
        plain->setObjectName("trackpadModifier_none");
        plain->setFixedSize(112,26);
        plain->setStyleSheet("QPushButton { border: 1px solid #434952; border-radius: 13px; background: transparent; } QPushButton:checked { border: 1px solid #58aaf1; background: #293e53; color: #a7d6ff; }");
        plain->setCheckable(true);
        plain->setChecked(true);
        plain->setFocusPolicy(Qt::NoFocus);
        modifierColumn->addWidget(plain);
        connect(plain,&QPushButton::clicked,this,[this]{
            for(auto *button:modifiers)button->setChecked(false);
            plain->setChecked(true);
        });
        const QStringList modifierNames{tr("⇧ Shift"),tr("⌃ Control"),tr("⌥ Option"),tr("⌘ Cmd")};
        for(int i=0;i<modifierNames.size();++i){
            auto *button=new QPushButton(modifierNames[i],selector);button->setCheckable(true);button->setFocusPolicy(Qt::NoFocus);button->setObjectName("trackpadModifier_"+QStringList{"shift","control","option","command"}.at(i));button->setFixedSize(112,26);button->setStyleSheet("QPushButton { border: 1px solid #434952; border-radius: 13px; background: transparent; } QPushButton:checked { border: 1px solid #58aaf1; background: #293e53; color: #a7d6ff; }");modifiers.append(button);modifierColumn->addWidget(button);
            connect(button,&QPushButton::toggled,this,[this]{updateModifierLayer();});
        }
        auto *pad=new QWidget(selector);pad->installEventFilter(this);pad->setObjectName("trackpadDirectionPad");
        pad->setStyleSheet("QWidget#trackpadDirectionPad { border: 1px solid #434952; border-radius: 8px; background: transparent; }");
        pad->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        auto *grid=new QGridLayout(pad);grid->setContentsMargins(14,12,14,12);grid->setSpacing(8);
        for(int column=0;column<3;++column)grid->setColumnStretch(column,1);
        directionGrid=grid;
        const QStringList labels{tr("← Left"),tr("Right →"),tr("↑ Up"),tr("↓ Down"),tr("↻ Clockwise"),tr("↺ Counterclockwise")};
        const auto gestures=TrackpadGestureBindings::gestures();
        const QPoint positions[]={{0,1},{2,1},{1,0},{1,2},{2,3},{0,3}};
        for(int i=0;i<gestures.size();++i){
            auto *button=new QPushButton(labels[i],pad);button->setCheckable(true);button->setFocusPolicy(Qt::NoFocus);button->setFixedHeight(38);button->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);directionLabels.append(labels[i]);button->setObjectName("trackpadAssignment_"+gestures[i]);
            button->setStyleSheet("QPushButton:checked { border: 1px solid #58aaf1; border-radius: 10px; color: #a7d6ff; background: #293e53; }");
            grid->addWidget(button,positions[i].y(),positions[i].x());directions.append(button);
            connect(button,&QPushButton::clicked,this,[this,i](bool checked){selectDirection(checked?i:-1);});
        }
        connect(fingers,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{
            if(count()==4 && page->currentData()=="edit" && panel->currentData()=="any" && timelineDragConfigured())
                table->setCurrentItem(table->topLevelItem(timelineIndex()));
            refresh();
            arm(true);
        });
        diagramRow->addWidget(pad,1);auto *centerRow=new QHBoxLayout;centerRow->addStretch(1);centerRow->addWidget(diagram,100);centerRow->addStretch(1);selectionLayout->addLayout(centerRow);
        selector->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);

        layout->addWidget(selector);
        auto *contextRow=new QHBoxLayout;
        page=new QComboBox(this);page->setObjectName("trackpadAssignmentPage");
        for(const auto &id:TrackpadGestureBindings::pages())page->addItem(workspacePageLabel(id),id);
        panel=new QComboBox(this);panel->setObjectName("trackpadAssignmentPanel");panel->hide();
        const QStringList panelLabels{tr("Application"),tr("Timeline"),tr("Viewer"),tr("Media Pool"),tr("Inspector"),tr("Mixer"),tr("Color wheels")};
        const auto panelIds=TrackpadGestureBindings::panels();for(int i=0;i<panelIds.size();++i)panel->addItem(panelLabels[i],panelIds[i]);
        context=new QComboBox(this);context->setObjectName("trackpadAssignmentContext");
        context->addItem(tr("Any selection"),"default");context->addItem(tr("Audio clip selected"),"audio");context->addItem(tr("Video clip selected"),"video");context->addItem(tr("Any selected clips"),"selected");
        contextRow->addWidget(page);contextRow->addWidget(context);contextRow->addStretch();
        mouseDrag=new QPushButton(tr("Assign Mouse Drag"),this);mouseDrag->setObjectName("trackpadAssignMouseDrag");
        mouseDrag->setToolTip(tr("Assign this finger and modifier layer to a native timeline drag in every direction. Lift to release."));contextRow->addWidget(mouseDrag);
        connect(mouseDrag,&QPushButton::clicked,this,[this]{
            if(!this->draft || page->currentData()!="edit" || panel->currentData()!="timeline")return;
            const bool remove=mouseDragAssigned();
            if(!remove && QMessageBox::question(this,tr("Assign Mouse Drag"),tr("Replace all direction assignments in this panel and modifier layer with Mouse Drag?"))!=QMessageBox::Yes)return;
            for(const auto &direction:TrackpadGestureBindings::gestures())TrackpadGestureBindings::assign(this->draft->value.bindings,count(),scope(panel->currentIndex()),direction,remove?QJsonObject{}:TrackpadGestureBindings::mouseDragBinding());
            this->draft->changed();refresh();arm();if(changed)changed();
        });
        clipDrag=new QPushButton(tr("Assign Drag Clips"),this);
        clipDrag->setObjectName("trackpadAssignClipDrag");
        clipDrag->setToolTip(tr("Drag a clip horizontally. Hold the vertical drag key to change tracks, then release it to move horizontally again."));
        contextRow->addWidget(clipDrag);
        clearGesture=new QPushButton(tr("Clear gesture"),this);
        clearGesture->setObjectName("trackpadClearGesture");
        clearGesture->setToolTip(tr("Clear this movement and modifier across all panels on this page."));
        contextRow->addWidget(clearGesture);
        connect(clearGesture,&QPushButton::clicked,this,[this]{save({{"type","none"}},true);});
        dragKey=new TrackpadDragKey(selector);
        dragKey->setToolTip(tr("During Drag Clips, hold this key to move between tracks. Release it to move left or right."));
        fingerRow->addWidget(new QLabel(tr("Hold during a clip drag to change tracks"),selector));
        fingerRow->addWidget(dragKey);
        connect(clipDrag,&QPushButton::clicked,this,[this]{assignClipDrag();});
        layout->addLayout(contextRow);
        dragSummary=new TrackpadDragSummary(this);
        layout->addWidget(dragSummary);
        heading=new QLabel(this);heading->setStyleSheet("font-weight: 600;");layout->addWidget(heading);
        table=new QTreeWidget(this);table->setObjectName("trackpadActiveGestureAssignments");table->setHeaderLabels({tr("Panel"),tr("Runs here"),tr("Assigned in")});
        table->header()->setSectionResizeMode(2,QHeaderView::Stretch);
        table->viewport()->installEventFilter(this);table->setRootIsDecorated(false);table->setAlternatingRowColors(true);table->header()->setSectionResizeMode(0,QHeaderView::Stretch);table->header()->setSectionResizeMode(1,QHeaderView::Stretch);
        for(int i=0;i<panelIds.size();++i)new QTreeWidgetItem(table,{panelLabels[i],{}});
        layout->addWidget(table,1);
        table->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(table,&QTreeWidget::customContextMenuRequested,this,[this](QPoint at){
            auto *row=table->itemAt(at);
            if(!row || selected<0 || row==table->topLevelItem(0))return;
            table->setCurrentItem(row);
            QMenu menu(this);
            menu.setProperty("unboundOwnMenu",true);
            menu.addAction(tr("Clear in %1 only").arg(panel->currentText()),this,[this]{save({{"type","none"}});});
            menu.addAction(tr("Use Application assignment"),this,[this]{save({});});
            menu.exec(table->viewport()->mapToGlobal(at));
        });
        status=new QLabel(this);status->setWordWrap(true);layout->addWidget(status);
        connect(table,&QTreeWidget::itemClicked,this,[this](QTreeWidgetItem *,int){arm(true);});
        connect(table,&QTreeWidget::itemDoubleClicked,this,[this](QTreeWidgetItem *row,int column){
            if(column==2)followSource(row->data(2,Qt::UserRole).toString());
        });
        connect(table,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *item,QTreeWidgetItem *){if(item){panel->setCurrentIndex(table->indexOfTopLevelItem(item));refresh();arm(true);}});
        connect(page,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();arm(true);});
        connect(context,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{refresh();arm(true);});
        selectDirection(0);table->setCurrentItem(table->topLevelItem(0));refresh();
    }
    QWidget *gestureSelector(){return selector;}
    TrackpadDragKey *verticalKey() const {return dragKey;}
    void setMotionPreview(QWidget *preview){directionGrid->addWidget(preview,1,1,Qt::AlignCenter);refresh();}
    void reloadProfile(){status->clear();refresh();arm();}
    void setNativeEditor(QWidget *value){editor=value;}
    void setCommandBrowser(NativeCommandBrowser *value){browser=value;if(browser){
        browser->setRemoveAssignment([guard=QPointer<TrackpadGestureAssignmentWidget>(this)](const QString &id,const QString &label){if(guard)guard->removeAssignment(id,label);});
        browser->assignRequested=[this]{assignSelected();};browser->catalogChanged=[this]{refresh();arm(true);};refresh();
    }}
    bool hasSelectedGesture() const{return selected>=0;}
    void resetSelectedGesture(){save({},true);}
    bool bindNativeCommands(){const bool bound=browser && editor && browser->bind(editor);arm(true);return bound;}
    std::function<void()> changed;
    std::function<void(QString,QString,int)> previewChanged;
private:
    std::shared_ptr<TrackpadProfileDraft> draft;QPointer<QWidget> editor;QPointer<NativeCommandBrowser> browser;
    QWidget *selector;QGridLayout *directionGrid=nullptr;QComboBox *fingers,*page,*panel,*context;QLabel *heading,*status;QStringList directionLabels;QTreeWidget *table=nullptr;
    QList<QPushButton *> directions,modifiers;QPushButton *mouseDrag=nullptr;
    QPushButton *clipDrag=nullptr,*clearGesture=nullptr;
    QPushButton *plain=nullptr;
    TrackpadDragKey *dragKey=nullptr;
    TrackpadDragSummary *dragSummary=nullptr;
    int selected=-1;
    int count()const{return fingers->currentIndex()==0?3:4;}
    QString gesture()const{return selected<0?QString():TrackpadGestureBindings::gestures().at(selected); }
    QString layer()const{
        QStringList keys;const QStringList names{"shift","control","option","command"};
        for(int i=0;i<modifiers.size();++i)if(modifiers[i]->isChecked())keys.append(names[i]);
        return TrackpadGestureBindings::combinedLayer(keys.join("+"),context->currentData().toString());
    }
    QString layerLabel()const {
        QStringList labels;for(auto *button:modifiers)if(button->isChecked())labels.append(button->text());
        if(labels.isEmpty())labels.append(tr("No modifier"));
        labels.append(context->currentText());
        return labels.join(" · ");
    }
    QString scope(int index)const{return TrackpadGestureBindings::contextKey(page->currentData().toString(),panel->itemData(index).toString(),layer());}
    TrackpadPhysics::Mode mode() const{return count()==3?draft->value.motion.three:draft->value.motion.four;}
    bool combined() const{return mode()==TrackpadPhysics::Mode::Combined;}
    bool mouseDragAssigned() const {
        if(!draft)return false;
        for(const auto &direction:TrackpadGestureBindings::gestures())if(!TrackpadGestureBindings::mouseDrag(TrackpadGestureBindings::explicitBinding(draft->value.bindings,count(),scope(panel->currentIndex()),direction)))return false;
        return true;
    }
    int timelineIndex() const {return panel->findData("timeline");}
    bool timelineDragConfigured() const {
        for(const auto &direction:TrackpadGestureBindings::clipDragDirections()) {
            const auto type=effective(timelineIndex(),direction)["type"].toString();
            if(type=="move-clips" || type=="clip-drag" || !TrackpadGestureBindings::verticalDragLabel(type).isEmpty())return true;
        }
        return false;
    }
    TrackpadClipDragAssignment dragAssignment() const {
        return {count(),context->currentData().toString(),draft->value.verticalDragKey};
    }
    bool pairedDrag() const {
        if(!draft || !combined() || !TrackpadGestureBindings::clipDragDirections().contains(gesture()))return false;
        const auto modifier=TrackpadGestureSession::modifierName(draft->value.verticalDragKey);
        const auto selection=context->currentData().toString();
        return layer()==selection || (!modifier.isEmpty() && layer()==TrackpadGestureBindings::combinedLayer(modifier,selection));
    }
    bool clipDragAssigned() const {
        if(!draft)return false;
        if(pairedDrag())return dragAssignment().assigned(draft->value.bindings);
        if(gesture()=="up" || gesture()=="down")
            return TrackpadGestureBindings::explicitBinding(draft->value.bindings,count(),scope(timelineIndex()),gesture())["type"]=="vertical-drag";
        for(const auto &direction:TrackpadGestureBindings::clipDragDirections())
            if(TrackpadGestureBindings::explicitBinding(draft->value.bindings,count(),scope(timelineIndex()),direction)["type"]!="clip-drag")
                return false;
        return true;
    }
    void assignClipDrag() {
        if(!draft || !clipDrag->isEnabled())return;
        const auto target=scope(timelineIndex());
        auto &bindings=draft->value.bindings;
        const auto directions=TrackpadGestureBindings::clipDragDirections();
        const bool remove=clipDragAssigned();
        if(pairedDrag()) {
            const auto assignment=dragAssignment();
            if(!remove && assignment.replaces(bindings) &&
               QMessageBox::question(this,tr("Assign Drag Clips"),
                  tr("Replace the Timeline swipe and rotation commands for this selection and its drag key?"))!=QMessageBox::Yes)return;
            assignment.apply(bindings,remove);
            table->setCurrentItem(table->topLevelItem(timelineIndex()));
            draft->changed();
            refresh();
            arm(true);
            if(changed)changed();
            return;
        }
        if(gesture()=="up" || gesture()=="down") {
            const auto binding=TrackpadGestureBindings::explicitBinding(bindings,count(),target,gesture());
            if(!remove && !binding.isEmpty() && binding["type"]!="none" &&
               QMessageBox::question(this,tr("Assign Vertical Drag"),
                   tr("Replace %1 on %2 in this Timeline layer?").arg(label(binding),assignmentLabel(gesture())))
                   !=QMessageBox::Yes)return;
            table->setCurrentItem(table->topLevelItem(timelineIndex()));
            save(remove?QJsonObject{}:QJsonObject{{"type","vertical-drag"}});
            return;
        }
        if(!remove) {
            for(const auto &direction:directions) {
                const auto type=TrackpadGestureBindings::explicitBinding(bindings,count(),target,direction)["type"].toString();
                if(type.isEmpty() || type=="none" || type=="clip-drag")continue;
                if(QMessageBox::question(this,tr("Assign Drag Clips"),tr("Replace horizontal swipe and rotation assignments in this Timeline layer?"))!=QMessageBox::Yes)return;
                break;
            }
        }
        for(const auto &direction:directions)
            TrackpadGestureBindings::assign(bindings,count(),target,direction,remove?QJsonObject{}:TrackpadGestureBindings::clipDragBinding());
        table->setCurrentItem(table->topLevelItem(timelineIndex()));
        draft->changed();
        refresh();
        arm();
        if(changed)changed();
    }
    bool visibleDirection(int index) const {
        if(!draft)return true;
        if(mode()==TrackpadPhysics::Mode::Circular)return index>=4;
        if(mode()==TrackpadPhysics::Mode::Linear || combined())return index<4;
        return true;
    }
    QJsonObject effective(int index,const QString &direction,QString *source=nullptr)const{
        const auto modifier=draft?TrackpadGestureSession::modifierName(draft->value.verticalDragKey):QString{};
        return TrackpadGestureBindings::resolve(draft?draft->value.bindings:QJsonObject{},count(),scope(index),direction,draft && combined(),source,modifier);
    }
    QString sourceLabel(const QString &source) const {
        if(source.isEmpty())return tr("Native default");
        const auto parts=source.split(':');
        const auto origin=parts.size()==3?parts[1]:QString("any");
        const auto keys=parts.last().split('+');
        QStringList labels{panel->itemText(panel->findData(origin))};
        const QStringList names{"shift","control","option","command"};
        for(int i=0;i<modifiers.size();++i)if(keys.contains(names[i]))labels.append(modifiers[i]->text());
        if(labels.size()==1)labels.append(tr("No modifier"));
        const int selection=context->findData(keys.last());
        if(selection>0)labels.append(context->itemText(selection));
        return labels.join(" · ");
    }
    void followSource(const QString &source) {
        if(source.isEmpty())return;
        const auto parts=source.split(':');
        const auto keys=parts.last().split('+');
        const QStringList names{"shift","control","option","command"};
        for(int i=0;i<modifiers.size();++i) {
            const QSignalBlocker guard(modifiers[i]);
            modifiers[i]->setChecked(keys.contains(names[i]));
        }
        const QSignalBlocker guard(context);
        context->setCurrentIndex(qMax(0,context->findData(keys.last())));
        table->setCurrentItem(table->topLevelItem(panel->findData(parts.size()==3?parts[1]:QString("any"))));
        refresh();arm(true);
    }
    static QString label(const QJsonObject &binding){
        const auto type=binding["type"].toString();
        if(type=="jog")return tr("Timeline Jog");
        if(type=="audio-level")return tr("Audio Level (continuous)");
        if(type=="move-clips")return tr("Drag Selected Clips");
        if(type=="clip-drag")return tr("Drag Clips");
        if(type=="vertical-drag")return tr("Vertical Clip Drag");
        if(!TrackpadGestureBindings::verticalDragLabel(type).isEmpty())return TrackpadGestureBindings::verticalDragLabel(type);
        if(TrackpadGestureBindings::mouseDrag(binding))return tr("Mouse Drag");
        if(type=="none")return tr("Unassigned");
        if(type=="roll")return tr("Roll");
        if(type=="trim-in")return tr("Trim In");
        if(type=="trim-out")return tr("Trim Out");
        return TrackpadGestureBindings::commandDisplayLabel(binding);
    }
    void updateModifierLayer(){refresh();arm(true);}
    void selectDirection(int index) {
        selected=index;
        for(int i=0;i<directions.size();++i)directions[i]->setChecked(i==index);
        if(table) {
            if(index<0){table->clearSelection();table->setCurrentItem(nullptr);}
            else table->setCurrentItem(table->topLevelItem(panel->currentIndex()));
        }
        refresh();arm(true);
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(table && event->type()==QEvent::MouseButtonPress && (object!=table->viewport() || !table->itemAt(static_cast<QMouseEvent *>(event)->pos()))) {selectDirection(-1);return false;}
        return QWidget::eventFilter(object,event);
    }
private:
    void refresh(){
        if(!table)return;
        plain->setChecked(std::none_of(modifiers.begin(),modifiers.end(),[](auto *key){return key->isChecked();}));
        if(draft && page->currentData()=="edit" && (panel->currentData()=="timeline" || panel->currentData()=="any"))
            dragSummary->refresh(draft->value.bindings,count(),context->currentData().toString(),combined(),
                                 draft->value.verticalDragKey,dragKey->text());
        else dragSummary->hide();
        if(mouseDrag){mouseDrag->setEnabled(page->currentData()=="edit" && panel->currentData()=="timeline" && (combined() || mode()==TrackpadPhysics::Mode::Linear));mouseDrag->setText(mouseDragAssigned()?tr("Remove Mouse Drag"):tr("Assign Mouse Drag"));}
        clearGesture->setEnabled(draft && selected>=0);
        if(clipDrag) {
            const bool vertical=gesture()=="up" || gesture()=="down";
            clipDrag->setEnabled(draft && selected>=0 && page->currentData()=="edit" && mode()!=TrackpadPhysics::Mode::Off);
            if(vertical)clipDrag->setText(clipDragAssigned()?tr("Remove Vertical Drag"):tr("Assign Vertical Drag"));
            else if(pairedDrag() && dragAssignment().paired())
                clipDrag->setText(clipDragAssigned()?tr("Remove Drag Clips"):tr("Assign Drag Clips + %1").arg(dragKey->text()));
            else clipDrag->setText(clipDragAssigned()?tr("Remove Drag Clips"):tr("Assign Drag Clips"));
        }
        if(selected>=0 && !visibleDirection(selected)) {
            selected=combined()?selected==5?0:1:mode()==TrackpadPhysics::Mode::Circular?4:0;
            for(int i=0;i<directions.size();++i)directions[i]->setChecked(i==selected);
        }
        directionLabels[0]=combined()?tr("←  ↺ Backward"):tr("← Left");directionLabels[1]=combined()?tr("Forward ↻  →"):tr("Right →");
        heading->setText(selected<0?tr("Select a gesture"):tr("Editing %1 · %2 · %3 · %4").arg(panel->currentText(),fingers->currentText(),layerLabel(),directionLabels[selected]));
        for(int i=0;i<table->topLevelItemCount();++i){
            auto *row=table->topLevelItem(i);
            QString source;
            const auto binding=selected<0?QJsonObject{}:effective(i,gesture(),&source);
            auto command=selected<0?QString():label(binding);
            if(binding["type"]=="move-clips" && i!=timelineIndex() && panel->itemData(i)!="any")
                command=tr("Requires selected timeline clips");
            row->setText(1,command);
            const bool inherited=!source.isEmpty() && source!=scope(i);
            row->setText(2,selected<0?QString():sourceLabel(source));
            row->setData(2,Qt::UserRole,inherited?source:QString());
            row->setToolTip(2,inherited?tr("Double-click to edit %1").arg(sourceLabel(source)):row->text(2));
        }
        for(int i=0;i<directions.size();++i) {
            directions[i]->setVisible(visibleDirection(i));
            const auto direction=TrackpadGestureBindings::gestures().at(i);
            const int target=panel->currentIndex();
            QString source;
            const auto name=label(effective(target,direction,&source));
            const auto explanation=combined() && i<2?(i==0?tr("Left swipe or counterclockwise rotation"):tr("Right swipe or clockwise rotation")):QString();
            directions[i]->setToolTip(assignmentLabel(direction)+"\n"+name+"\n"+sourceLabel(source)+(explanation.isEmpty()?QString():"\n"+explanation));
            directions[i]->setFixedHeight(explanation.isEmpty()?38:54);
            const auto timeline=effective(timelineIndex(),direction);
            const auto contextName=target==0 && page->currentData()=="edit" && timeline!=effective(target,direction)
                ?tr("Timeline · %1\nApplication · %2").arg(label(timeline),name):name;
            if(contextName!=name)directions[i]->setFixedHeight(explanation.isEmpty()?54:68);
            directions[i]->setText(directionLabels[i]+"\n"+contextName+(explanation.isEmpty()?QString():"\n"+explanation));
        }
        if(browser && draft) {
            QHash<QString,QStringList> labels;
            for(const auto &direction:TrackpadGestureBindings::gestures()) {
                if(!visibleDirection(TrackpadGestureBindings::gestures().indexOf(direction)))continue;
                const auto id=bindingId(effective(panel->currentIndex(),direction));
                if(!id.isEmpty())labels[id].append(assignmentLabel(direction));
            }
            browser->setAssignments(std::move(labels));
        }
        if(previewChanged)previewChanged(gesture(),selected<0?QString():label(effective(panel->currentIndex(),gesture())),count());
    }
    static QString bindingId(const QJsonObject &binding) {
        const auto type=binding["type"].toString();
        if(type=="command")return binding["id"].toString();
        if(type=="move-clips" || type=="clip-drag")return "speed-editor.native.move";
        if(type=="vertical-drag")return {};
        if(!TrackpadGestureBindings::verticalDragLabel(type).isEmpty())return type;
        if(type=="none" || type.isEmpty())return {};
        return "speed-editor.native."+type;
    }
    QString assignmentLabel(const QString &direction) const {
        const auto index=TrackpadGestureBindings::gestures().indexOf(direction);
        QStringList keys;
        for(auto *button:modifiers)if(button->isChecked())keys.append(button->text().section(' ',0,0));
        const auto modifier=keys.isEmpty()?QString():keys.join("")+" ";
        const auto arrow=QStringList{"←","→","↑","↓","↻","↺"}.at(index);
        const auto motion=combined() && index<2?(index==0?QString("← ↺"):QString("→ ↻")):arrow;
        return panel->currentText()+" · "+QString::number(count())+tr(" fingers · ")+modifier+motion;
    }
    void removeAssignment(const QString &id,const QString &label) {
        if(!draft || selected<0)return;
        const auto directions=TrackpadGestureBindings::gestures();
        for(int i=0;i<directions.size();++i)if(visibleDirection(i) && assignmentLabel(directions[i])==label && bindingId(effective(panel->currentIndex(),directions[i]))==id){
            if(selected!=i)selectDirection(i);
            save({{"type","none"}},true);
            return;
        }
    }
    void arm(bool reveal=false){if(browser){if(selected<0){browser->cancelChoosing();browser->clearCommandSelection();}else {
        if(reveal){const auto id=bindingId(effective(panel->currentIndex(),gesture()));if(!id.isEmpty())browser->revealCommand(id);else browser->clearCommandSelection();}
        browser->chooseFor(heading->text().mid(tr("Editing ").size()),false);
    }}}
    void assignSelected(){
        if(!browser || selected<0)return;
        const auto id=browser->selectedCommand();const auto direction=gesture();const bool edit=page->currentData()=="edit";
        if(!TrackpadGestureBindings::verticalDragLabel(id).isEmpty()) {
            if(!edit || !TrackpadGestureBindings::clipDragDirections().contains(direction)) {
                status->setText(tr("Select Left, Right or a rotation on the Edit timeline."));
                arm();
                return;
            }
            table->setCurrentItem(table->topLevelItem(timelineIndex()));
            save({{"type",id}});
            return;
        }
        if(id=="speed-editor.native.audio-level" && edit){save({{"type","audio-level"}});return;}
        if(id=="speed-editor.native.move" && edit && direction!="up" && direction!="down"){
            if(count()==4 && combined() && panel->currentData()=="any")table->setCurrentItem(table->topLevelItem(timelineIndex()));
            save({{"type","move-clips"}});
            return;
        }
        if(edit && direction!="up" && direction!="down"){
            if(id=="speed-editor.native.roll"){save({{"type","roll"}});return;}
            if(id=="speed-editor.native.trim-in"){save({{"type","trim-in"}});return;}
            if(id=="speed-editor.native.trim-out"){save({{"type","trim-out"}});return;}
        }
        if(id=="speed-editor.native.jog" && edit){save({{"type","jog"}});return;}
        const auto descriptor=browser->commandDescriptor(id);
        if (descriptor.nativeId.startsWith("workspaceWIPlugins_") &&
            browser->commandLabel(id)=="Clip Color Selector") {
            save({{"type","command"},{"id","clip-color.selector"},{"label","Clip Color Selector"},{"repeat",false}});
            return;
        }
        if(!NativeCommandDispatch::supports(descriptor)){
            status->setText(descriptor.context.id.isEmpty()?tr("This command requires a compatible input or direction. Select another command."):
                tr("This command belongs to %1. Gesture assignments currently support Application commands. Choose its Application equivalent if available.").arg(descriptor.context.label));
            arm();return;
        }
        save({{"type","command"},{"id",id},{"label",browser->commandLabel(id)},
              {"repeat",TrackpadGestureBindings::navigationCommand(id)}});
    }
    void save(const QJsonObject &binding,bool allPanels=false){
        if(!draft || selected<0)return;
        if(allPanels || panel->currentData()=="any")
            TrackpadGestureBindings::assignAcrossPanels(draft->value.bindings,count(),page->currentData().toString(),
                                                        layer(),gesture(),combined(),binding);
        else if(combined())TrackpadGestureBindings::assignPair(draft->value.bindings,count(),scope(panel->currentIndex()),gesture(),binding);
        else TrackpadGestureBindings::assign(draft->value.bindings,count(),scope(panel->currentIndex()),gesture(),binding);
        draft->changed();status->setText(tr("Assignment changed. Save to apply."));refresh();arm();if(changed)changed();
    }
};
}
