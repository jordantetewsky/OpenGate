// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorassignmentfield.h"
#include <QHeaderView>
#include <QScrollBar>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>

namespace Unbound {
// Scrollable gesture/layer presentation and selection. All mutations are requests
// to the existing profile owner; individual fields own their controls.
class SpeedEditorAssignmentRows : public QTreeWidget {
public:
    using Labels=std::function<QString(const QString &)>;
    explicit SpeedEditorAssignmentRows(QWidget *parent):QTreeWidget(parent) {
        setObjectName("openGateSpeedEditorAssignments");setColumnCount(2);
        setHeaderLabels({"Gesture","Assignment"});setRootIsDecorated(false);setIndentation(0);
        setAlternatingRowColors(true);setSelectionMode(QAbstractItemView::SingleSelection);
        setEditTriggers(QAbstractItemView::NoEditTriggers);
        header()->setSectionResizeMode(0,QHeaderView::ResizeToContents);header()->setSectionResizeMode(1,QHeaderView::Stretch);
        header()->setMinimumSectionSize(fontMetrics().horizontalAdvance("Gesture")+24);
        setMinimumHeight(fontMetrics().height()*7);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        connect(this,&QTreeWidget::currentItemChanged,this,[this](QTreeWidgetItem *,QTreeWidgetItem *previous){
            if(updating)return;
            if(previous)if(auto field=dynamic_cast<SpeedEditorAssignmentField *>(itemWidget(previous,1)))field->cancelChoosing();
            if(selectionUpdated)selectionUpdated();
        });
    }
    QString selectedGesture() const {return currentItem()?currentItem()->data(0,Qt::UserRole).toString():QString();}
    QString selectedModifier() const {return currentItem()?currentItem()->data(0,Qt::UserRole+1).toString():QString();}
    std::function<void()> selectionUpdated,chooseCommandRequested;
    std::function<void(QString,QString,QJsonObject)> editRequested;
    void showAssignments(const QString &key,const QString &behavior,const QJsonObject &controls,bool writable,const Labels &labels) {
        const auto previous=selectedGesture(),previousModifier=selectedModifier();const int scroll=verticalScrollBar()->value();
        const QSignalBlocker block(this);updating=true;
        const auto control=controls[key].toObject(),base=control["gestures"].toObject(),layers=control["modifiers"].toObject();
        QStringList modifiers;
        for(const auto &id:speedEditorControlIds())if(id!=key && id!="dial" &&
            (controls[id].toObject()["behavior"]=="modifier" || layers.contains(id)))modifiers.append(id);
        const auto shape=key+'|'+behavior+'|'+modifiers.join('|');
        const bool rebuild=shape!=structure;
        if(rebuild){clear();structure=shape;}
        if(!key.isEmpty() && behavior!="modifier") {
            QStringList groups{QString()};groups.append(modifiers);
            QTreeWidgetItem *first=nullptr,*selected=nullptr;
            int groupIndex=0;
            for(const auto &modifier:groups) {
                const bool active=modifier.isEmpty() || controls[modifier].toObject()["behavior"]=="modifier";
                QTreeWidgetItem *group=nullptr;
                if(!modifiers.isEmpty()) {
                    group=rebuild?new QTreeWidgetItem(this):topLevelItem(groupIndex);
                    const auto normal=modifiers.size()==1?"Without "+speedEditorControlName(modifiers.first())+" held":"Without a modifier held";
                    group->setText(0,modifier.isEmpty()?normal:"While "+speedEditorControlName(modifier)+" is held"+(active?"":" (inactive)"));
                    group->setFirstColumnSpanned(true);group->setFlags(Qt::ItemIsEnabled);group->setExpanded(true);
                }
                ++groupIndex;
                const auto bindings=modifier.isEmpty()?base:layers[modifier].toObject();
                int rowIndex=0;
                for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                    auto row=rebuild?(group?new QTreeWidgetItem(group):new QTreeWidgetItem(this)):
                        group?group->child(rowIndex):topLevelItem(rowIndex);
                    ++rowIndex;row->setText(0,SpeedEditorProfile::gestureLabel(gesture));
                    row->setData(0,Qt::UserRole,gesture);row->setData(0,Qt::UserRole+1,modifier);
                    if(!first)first=row;if(gesture==previous && modifier==previousModifier)selected=row;
                    auto field=rebuild?new SpeedEditorAssignmentField(this):dynamic_cast<SpeedEditorAssignmentField *>(itemWidget(row,1));
                    const auto binding=bindings[gesture].toObject();
                    auto description=speedEditorControlName(key)+" · "+SpeedEditorProfile::gestureLabel(gesture);
                    if(!modifier.isEmpty())description+=" · while "+speedEditorControlName(modifier)+" held"+(active?"":" (inactive)");
                    field->present(binding,labels(binding["command"].toString()),!modifier.isEmpty(),title(base[gesture].toObject(),labels),writable,description);
                    row->setToolTip(0,description);
                    if(rebuild) {
                        setItemWidget(row,1,field);
                        field->chooseRequested=[this,row]{setCurrentItem(row);if(chooseCommandRequested)chooseCommandRequested();};
                        field->editRequested=[this,row,gesture,modifier](const QJsonObject &value){
                            setCurrentItem(row);if(editRequested)editRequested(gesture,modifier,value);
                        };
                    }
                    row->setSizeHint(1,field->sizeHint());
                }
            }
            setCurrentItem(selected?selected:first);
        }
        verticalScrollBar()->setValue(scroll);updating=false;
        if(selectionUpdated)selectionUpdated();
    }
private:
    bool updating=false;
    QString structure;
    static QString title(const QJsonObject &value,const Labels &labels) {
        if(value["disabled"]==true)return "Disabled";
        const auto command=value["command"].toString();if(command.isEmpty())return "Native behavior";
        const auto label=labels(command);return label.isEmpty()?"Unavailable: "+command:label;
    }
};
}
