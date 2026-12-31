// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorassignmentfield.h"
#include "speededitornativecommands.h"
#include "../platform/nativecommandidentity.h"
#include <QHeaderView>
#include <QScrollBar>
#include <QSet>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

namespace Unbound {
// One native-style context/gesture table. Owns explicit editor selection only;
// fields request mutations from the existing profile owner.
class SpeedEditorAssignmentRows : public QTreeWidget {
public:
    using Labels=std::function<QString(const QString &)>;
    explicit SpeedEditorAssignmentRows(QWidget *parent):QTreeWidget(parent) {
        setObjectName("openGateSpeedEditorAssignments");setColumnCount(2);
        setHeaderLabels({"Panel / Gesture","Command"});setRootIsDecorated(true);setIndentation(14);
        setAlternatingRowColors(true);setSelectionMode(QAbstractItemView::SingleSelection);
        setEditTriggers(QAbstractItemView::NoEditTriggers);
        header()->setSectionResizeMode(0,QHeaderView::Interactive);header()->resizeSection(0,210);
        header()->setSectionResizeMode(1,QHeaderView::Stretch);
        header()->setMinimumSectionSize(fontMetrics().horizontalAdvance("Gesture")+24);
        setMinimumHeight(fontMetrics().height()*9);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        connect(this,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *item,QTreeWidgetItem *previous){
            if(updating)return;
            if(previous)if(auto field=dynamic_cast<SpeedEditorAssignmentField *>(itemWidget(previous,1)))field->cancelChoosing();
            if(item) {
                activeContext=item->data(0,Qt::UserRole+2).toString();
                if(item->data(0,Qt::UserRole).isValid()) {
                    activeGesture=item->data(0,Qt::UserRole).toString();activeModifier=item->data(0,Qt::UserRole+1).toString();
                }
                auto root=item;while(root->parent())root=root->parent();root->setExpanded(true);
            }
            if(selectionUpdated)selectionUpdated();
        });
    }
    QString selectedGesture() const {return activeGesture;}
    QString selectedModifier() const {return activeModifier;}
    QString selectedContext() const {return activeContext;}
    QString selectedLabel() const {
        for(int i=0;i<topLevelItemCount();++i)if(topLevelItem(i)->data(0,Qt::UserRole+2).toString()==activeContext)return topLevelItem(i)->text(0);
        return "Application";
    }
    bool selectContext(const QString &context) {
        for(int i=0;i<topLevelItemCount();++i) {
            auto root=topLevelItem(i);if(root->data(0,Qt::UserRole+2).toString()!=context)continue;
            root->setExpanded(true);QTreeWidgetItem *target=root;
            for(QTreeWidgetItemIterator it(root);*it;++it) {
                if((*it)!=root && (*it)->data(0,Qt::UserRole+2).toString()!=context)break;
                if((*it)->data(0,Qt::UserRole)==activeGesture && (*it)->data(0,Qt::UserRole+1)==activeModifier){target=*it;break;}
            }
            activeContext=context;setCurrentItem(target);scrollToItem(root);return true;
        }
        return false;
    }
    std::function<void()> selectionUpdated,chooseCommandRequested;
    std::function<void(QString,QString,QJsonObject)> editRequested;
    std::function<void(QString,QString,QString)> revealRequested;
    void showAssignments(const QString &key,const QString &behavior,const QJsonObject &controls,bool writable,
                         const Labels &labels,QList<NativeCommandIdentity::Context> scopes={}) {
        const int scroll=verticalScrollBar()->value();const QSignalBlocker block(this);updating=true;
        if(scopes.isEmpty() || !scopes.first().id.isEmpty())scopes.prepend({{},"Application"});
        QSet<QString> known;QStringList scopeIds;for(const auto &scope:scopes){known.insert(scope.id);scopeIds.append(scope.id);}
        const auto control=controls[key].toObject(),contexts=control["contexts"].toObject();
        for(auto it=contexts.begin();it!=contexts.end();++it)if(!known.contains(it.key())) {
            scopes.append({it.key(),it.key()+" (unavailable)"});scopeIds.append(it.key());
        }
        QStringList modifiers;
        for(const auto &id:speedEditorControlIds())if(id!=key && id!="dial") {
            bool used=controls[id].toObject()["behavior"]=="modifier" || control["modifiers"].toObject().contains(id);
            for(auto it=contexts.begin();it!=contexts.end();++it)used=used || it.value().toObject()["modifiers"].toObject().contains(id);
            if(used)modifiers.append(id);
        }
        const auto shape=key+'|'+behavior+'|'+modifiers.join('|')+'|'+scopeIds.join('|');const bool rebuild=shape!=structure;
        if(rebuild){clear();structure=shape;}
        const auto gestures=SpeedEditorProfile::gestures(behavior);
        if(!gestures.contains(activeGesture)){activeGesture=gestures.value(0);activeModifier.clear();}
        if(!activeModifier.isEmpty() && !modifiers.contains(activeModifier))activeModifier.clear();
        if(!scopeIds.contains(activeContext))activeContext.clear();
        QTreeWidgetItem *selected=nullptr;
        if(!key.isEmpty() && behavior!="modifier")for(int scopeIndex=0;scopeIndex<scopes.size();++scopeIndex) {
            const auto scope=scopes[scopeIndex];
            auto root=rebuild?new QTreeWidgetItem(this):topLevelItem(scopeIndex);
            root->setText(0,scope.label);root->setData(0,Qt::UserRole+2,scope.id);
            if(rebuild)root->setExpanded(scope.id==activeContext);
            const auto local=scope.id.isEmpty()?control:contexts[scope.id].toObject();
            const auto base=local["gestures"].toObject(),layers=local["modifiers"].toObject();
            int assignmentCount=base.size();for(auto it=layers.begin();it!=layers.end();++it)assignmentCount+=it.value().toObject().size();
            root->setText(1,assignmentCount?QString("%1 assignment%2").arg(assignmentCount).arg(assignmentCount==1?"":"s"):QString());
            QStringList groups{QString()};groups.append(modifiers);int groupIndex=0;
            for(const auto &modifier:groups) {
                const bool active=modifier.isEmpty() || controls[modifier].toObject()["behavior"]=="modifier";
                auto group=root;
                if(!modifiers.isEmpty()) {
                    group=rebuild?new QTreeWidgetItem(root):root->child(groupIndex);
                    group->setText(0,modifier.isEmpty()?"Without a modifier held":"While "+speedEditorControlName(modifier)+" is held"+(active?"":" (inactive)"));
                    group->setData(0,Qt::UserRole+2,scope.id);group->setFirstColumnSpanned(true);group->setExpanded(true);
                }
                ++groupIndex;const auto bindings=modifier.isEmpty()?base:layers[modifier].toObject();int rowIndex=0;
                for(const auto &gesture:gestures) {
                    auto row=rebuild?new QTreeWidgetItem(group):group->child(rowIndex++);
                    row->setText(0,SpeedEditorProfile::gestureLabel(gesture));row->setData(0,Qt::UserRole,gesture);
                    row->setData(0,Qt::UserRole+1,modifier);row->setData(0,Qt::UserRole+2,scope.id);
                    if(scope.id==activeContext && gesture==activeGesture && modifier==activeModifier)selected=row;
                    auto field=rebuild?new SpeedEditorAssignmentField(this):dynamic_cast<SpeedEditorAssignmentField *>(itemWidget(row,1));
                    const auto binding=bindings[gesture].toObject();const auto nativeName=SpeedEditorNativeCommands::nativeLabel(key,gesture);
                    auto inherited=control["gestures"].toObject()[gesture].toObject();
                    if(!modifier.isEmpty()) {
                        const auto applicationLayer=control["modifiers"].toObject()[modifier].toObject()[gesture].toObject();
                        if(!scope.id.isEmpty() && !applicationLayer.isEmpty())inherited=applicationLayer;
                        else if(base.contains(gesture))inherited=base[gesture].toObject();
                    }
                    auto description=scope.label+" · "+speedEditorControlName(key)+" · "+SpeedEditorProfile::gestureLabel(gesture);
                    if(!modifier.isEmpty())description+=" · while "+speedEditorControlName(modifier)+" held"+(active?"":" (inactive)");
                    const bool pressOnly=key=="audio_only" || key=="video_only" || key=="ripl_del" || key=="stop_play";
                    const bool available=!pressOnly || gesture=="press";
                    if(!available)description+=" · This button only reports a single press.";
                    field->present(binding,labels(binding["command"].toString()),!modifier.isEmpty() || !scope.id.isEmpty(),
                        inherited.isEmpty() || inherited["native"]==true?nativeName:title(inherited,labels),writable && available,description,nativeName);
                    field->setEnabled(available);
                    row->setToolTip(0,description);
                    if(rebuild) {
                        setItemWidget(row,1,field);
                        field->revealRequested=[this,row,key,gesture,modifier]{setCurrentItem(row);if(revealRequested)revealRequested(key,gesture,modifier);};
                        field->chooseRequested=[this,row]{setCurrentItem(row);if(chooseCommandRequested)chooseCommandRequested();};
                        field->editRequested=[this,row,gesture,modifier](const QJsonObject &value){setCurrentItem(row);if(editRequested)editRequested(gesture,modifier,value);};
                    }
                    row->setSizeHint(1,field->sizeHint());
                }
            }
        }
        if(selected)setCurrentItem(selected);
        verticalScrollBar()->setValue(scroll);updating=false;
    }
private:
    bool updating=false;
    QString structure,activeContext,activeGesture,activeModifier;
    static QString title(const QJsonObject &value,const Labels &labels) {
        if(value["unassigned"]==true)return "Unassigned";
        if(value["disabled"]==true)return "Disabled";
        const auto command=value["command"].toString();if(command.isEmpty())return "Native behavior";
        const auto label=labels(command);return label.isEmpty()?"Unavailable: "+command:label;
    }
};
}
