// SPDX-License-Identifier: MIT
#pragma once
#include "speededitorprofile.h"
#include <QComboBox>
#include <QEvent>
#include <QHeaderView>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <functional>

namespace Unbound {
// Scrollable assignment presentation and row selection. Sends edit requests;
// never owns profiles, writes files, or dispatches commands.
class SpeedEditorAssignmentRows : public QTreeWidget {
public:
    using Labels=std::function<QString(const QString &)>;
    explicit SpeedEditorAssignmentRows(QWidget *parent):QTreeWidget(parent) {
        setObjectName("openGateSpeedEditorAssignments");setColumnCount(2);
        setHeaderLabels({"Gesture","Assignment"});setRootIsDecorated(false);setIndentation(0);
        setAlternatingRowColors(true);setSelectionMode(QAbstractItemView::SingleSelection);
        setEditTriggers(QAbstractItemView::NoEditTriggers);
        header()->setSectionResizeMode(0,QHeaderView::ResizeToContents);header()->setSectionResizeMode(1,QHeaderView::Stretch);
        setMinimumHeight(fontMetrics().height()*7);setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Expanding);
        connect(this,&QTreeWidget::currentItemChanged,this,[this]{if(!updating && selectionUpdated)selectionUpdated();});
    }
    QString selectedGesture() const {return currentItem()?currentItem()->data(0,Qt::UserRole).toString():QString();}
    QString selectedModifier() const {return currentItem()?currentItem()->data(0,Qt::UserRole+1).toString():QString();}
    std::function<void()> selectionUpdated;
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
                auto group=rebuild?new QTreeWidgetItem(this):topLevelItem(groupIndex);++groupIndex;
                group->setText(0,modifier.isEmpty()?"Normally":"While "+speedEditorControlName(modifier)+" is held"+(active?"":" (inactive)"));
                group->setFirstColumnSpanned(true);group->setFlags(Qt::ItemIsEnabled);group->setExpanded(true);
                const auto bindings=modifier.isEmpty()?base:layers[modifier].toObject();
                int rowIndex=0;
                for(const auto &gesture:SpeedEditorProfile::gestures(behavior)) {
                    auto row=rebuild?new QTreeWidgetItem(group,{SpeedEditorProfile::gestureLabel(gesture)}):group->child(rowIndex);++rowIndex;
                    row->setData(0,Qt::UserRole,gesture);row->setData(0,Qt::UserRole+1,modifier);
                    if(!first)first=row;if(gesture==previous && modifier==previousModifier)selected=row;
                    auto choice=rebuild?new QComboBox(this):qobject_cast<QComboBox *>(itemWidget(row,1));
                    const QSignalBlocker choiceBlock(choice);choice->clear();
                    choice->setObjectName("openGateSpeedEditorAssignment_"+modifier+"_"+gesture);
                    choice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);choice->setMinimumContentsLength(10);
                    choice->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);choice->setEnabled(writable);
                    const auto binding=bindings[gesture].toObject();
                    if(!modifier.isEmpty())choice->addItem("Normal: "+title(base[gesture].toObject(),labels),"inherit");
                    choice->addItem("Native","native");choice->addItem("Disabled","disabled");
                    if(!binding["command"].toString().isEmpty())choice->addItem(title(binding,labels),binding["command"].toString());
                    const auto kind=binding["disabled"]==true?QString("disabled"):binding["native"]==true?QString("native"):
                        !binding["command"].toString().isEmpty()?binding["command"].toString():modifier.isEmpty()?QString("native"):QString("inherit");
                    choice->setCurrentIndex(choice->findData(kind));
                    auto tooltip=SpeedEditorProfile::gestureLabel(gesture)+": "+choice->currentText();
                    if(!modifier.isEmpty())tooltip="While "+speedEditorControlName(modifier)+" is held"+(active?"":" (inactive)")+"\n"+tooltip;
                    if(!binding["command"].toString().isEmpty())tooltip+="\nCommand: "+binding["command"].toString();
                    choice->setToolTip(tooltip);row->setToolTip(0,tooltip);row->setToolTip(1,tooltip);
                    choice->setProperty("gesture",gesture);choice->setProperty("modifier",modifier);choice->installEventFilter(this);
                    if(rebuild)setItemWidget(row,1,choice);
                    if(rebuild)connect(choice,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,choice,gesture,modifier](int index){
                        if(updating || index<0 || !editRequested)return;
                        const auto kind=choice->itemData(index).toString();QJsonObject value;
                        if(kind=="disabled")value={{"disabled",true}};
                        else if(kind=="native" && !modifier.isEmpty())value={{"native",true}};
                        else if(kind!="native" && kind!="inherit")return;
                        editRequested(gesture,modifier,value);
                    });
                }
            }
            setCurrentItem(selected?selected:first);
        }
        verticalScrollBar()->setValue(scroll);updating=false;
        if(selectionUpdated)selectionUpdated();
    }
protected:
    bool eventFilter(QObject *object,QEvent *event) override {
        if(!updating && (event->type()==QEvent::FocusIn || event->type()==QEvent::MouseButtonPress)) {
            for(QTreeWidgetItemIterator it(this);*it;++it)if((*it)->data(0,Qt::UserRole)==object->property("gesture") &&
                (*it)->data(0,Qt::UserRole+1)==object->property("modifier")){setCurrentItem(*it);break;}
        }
        return QTreeWidget::eventFilter(object,event);
    }
private:
    bool updating=false;
    QString structure;
    static QString title(const QJsonObject &value,const Labels &labels) {
        if(value["disabled"]==true)return "Disabled";
        const auto command=value["command"].toString();if(command.isEmpty())return "Native";
        const auto label=labels(command);return label.isEmpty()?"Unavailable: "+command:label;
    }
};
}
