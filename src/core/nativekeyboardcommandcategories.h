// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandmodel.h"
#include "gesturespeedkeyeditor.h"
#include "diagnostics.h"
#include <QStandardItemModel>
#include <QPointer>
#include <QTimer>
#include <algorithm>

namespace Unbound {
// Presents the installed native workflow commands in sibling keyboard categories.
// The original ActionEntry and its persistent index remain owned by Resolve.
class NativeKeyboardCommandCategories : public QObject {
public:
    static constexpr int presentationRole=Qt::UserRole+700;
    static constexpr int recordRole=357;
    static constexpr int categoryRole=358;
    static void install(QWidget *host,QWidget *editor,KeyboardLayerDraft *draft=nullptr,
                        std::function<QString()> profile={},std::function<void()> changed={}) {
        if(!host || host->findChild<QObject *>("openGateNativeKeyboardCategories"))return;
        auto *commands=qobject_cast<QStandardItemModel *>(nativeCommandModel(editor));
        if(!commands)return;
        QTreeView *results=nullptr,*navigation=nullptr;
        QStandardItemModel *categories=nullptr;
        for(auto *view:host->findChildren<QTreeView *>()) {
            auto *model=source(view->model());
            if(model==commands){if(results)return;results=view;continue;}
            auto *items=qobject_cast<QStandardItemModel *>(model);
            if(items && find(items,"OpenGate UI").isValid()){
                if(navigation)return;
                navigation=view;categories=items;
            }
        }
        if(!results || !navigation || !categories)return;
        auto *owner=new NativeKeyboardCommandCategories(host,commands,categories,results,navigation);
        if(draft && profile && changed)owner->attachSpeedKey(host,*draft,std::move(profile),std::move(changed));
    }
private:
    void attachSpeedKey(QWidget *host,KeyboardLayerDraft &draft,std::function<QString()> profile,
                        std::function<void()> changed) {
        auto *layout=qobject_cast<QBoxLayout *>(host->layout());
        auto *parent=host;
        if(!layout && host->parentWidget()) {
            parent=host->parentWidget();
            layout=qobject_cast<QBoxLayout *>(parent->layout());
        }
        if(!layout || !navigation->selectionModel())return;
        auto *field=new GestureSpeedKeyEditor(parent,draft,std::move(profile),std::move(changed));
        layout->insertWidget(parent==host?0:layout->indexOf(host),field);
        const auto update=[this,field]{
            const bool selected=navigation && navigation->currentIndex().data().toString()=="OpenGate UI";
            if(selected)field->refresh();
            field->setVisible(selected);
        };
        connect(navigation->selectionModel(),&QItemSelectionModel::currentChanged,field,update);
        update();
    }
    struct Alias {QPersistentModelIndex original,presentation;};
    QPointer<QStandardItemModel> commands,categories;
    QPointer<QTreeView> results,navigation;
    QList<Alias> aliases;
    QTimer refresh;
    bool changing=false;
    static QAbstractItemModel *source(QAbstractItemModel *model){
        while(auto *proxy=qobject_cast<QAbstractProxyModel *>(model))model=proxy->sourceModel();
        return model;
    }
    static QModelIndex find(QAbstractItemModel *model,const QString &name,const QModelIndex &parent={}) {
        for(int row=0;model && row<model->rowCount(parent);++row){
            const auto index=model->index(row,0,parent);
            if(index.data().toString()==name)return index;
            const auto child=find(model,name,index);if(child.isValid())return child;
        }
        return {};
    }
    static QModelIndex mapToView(QAbstractItemModel *model,QModelIndex index) {
        if(!model || !index.isValid())return {};
        if(model==index.model())return index;
        if(auto *proxy=qobject_cast<QAbstractProxyModel *>(model))
            return proxy->mapFromSource(mapToView(proxy->sourceModel(),index));
        return {};
    }
    static QString shortLabel(const QString &name){
        if(name.startsWith("OpenGate - Speed Editor - "))return name.mid(QString("OpenGate - Speed Editor - ").size());
        if(name=="OpenGate - Edit - Stabilize")return "Stabilize Clip";
        if(name=="OpenGate - Edit - Toggle Fixed Playhead")return "Fixed Playhead";
        return {};
    }
    NativeKeyboardCommandCategories(QWidget *host,QStandardItemModel *commands,QStandardItemModel *categories,QTreeView *results,QTreeView *navigation)
        :QObject(host),commands(commands),categories(categories),results(results),navigation(navigation){
        setObjectName("openGateNativeKeyboardCategories");refresh.setSingleShot(true);
        connect(&refresh,&QTimer::timeout,this,[this]{rebuild();});
        const auto queue=[this]{if(!changing)refresh.start(0);};
        for(auto *model:{commands,categories}){
            connect(model,&QAbstractItemModel::modelReset,this,queue);
            connect(model,&QAbstractItemModel::rowsInserted,this,queue);
            connect(model,&QAbstractItemModel::rowsRemoved,this,queue);
        }
        connect(commands,&QAbstractItemModel::dataChanged,this,[this](const QModelIndex &first,const QModelIndex &last,const QVector<int> &roles){
            if(changing || !this->commands)return;
            changing=true;
            for(const auto &alias:aliases){
                if(!alias.original.isValid() || !alias.presentation.isValid())continue;
                for(int column=0;column<this->commands->columnCount();++column){
                    auto original=alias.original.sibling(alias.original.row(),column);
                    auto presented=alias.presentation.sibling(alias.presentation.row(),column);
                    if(original.parent()!=first.parent() || original.row()<first.row() || original.row()>last.row() ||
                       column<first.column() || column>last.column())continue;
                    auto data=this->commands->itemData(original);
                    if(!roles.isEmpty())for(auto it=data.begin();it!=data.end();){if(!roles.contains(it.key()))it=data.erase(it);else ++it;}
                    if(column==0){data.remove(Qt::DisplayRole);data.remove(Qt::EditRole);}
                    data.remove(presentationRole);this->commands->setItemData(presented,data);
                }
            }
            changing=false;
        });
        if(results->model()){
            connect(results->model(),&QAbstractItemModel::layoutChanged,this,[this]{hideOriginals();});
            connect(results->model(),&QAbstractItemModel::modelReset,this,[this]{hideOriginals();});
            connect(results->model(),&QAbstractItemModel::rowsInserted,this,[this]{hideOriginals();});
        }
        if(results->selectionModel())connect(results->selectionModel(),&QItemSelectionModel::currentChanged,this,
            [this](const QModelIndex &current){if(!changing)revealPresentation(current);});
        rebuild();
    }
    void revealPresentation(QModelIndex current){
        if(!results || !navigation || !current.isValid())return;
        for(const auto &alias:aliases){
            if(mapToView(results->model(),alias.original)!=current.sibling(current.row(),0))continue;
            const QPersistentModelIndex target=alias.presentation;
            QTimer::singleShot(0,this,[this,target]{
                if(!target.isValid() || !results || !navigation)return;
                auto index=mapToView(results->model(),target);
                if(!index.isValid()){
                    const auto category=find(categories,target.parent().data().toString());
                    const auto visible=mapToView(navigation->model(),category);
                    if(visible.isValid())navigation->setCurrentIndex(visible);
                    index=mapToView(results->model(),target);
                }
                if(!index.isValid())return;
                for(auto parent=index.parent();parent.isValid();parent=parent.parent())results->expand(parent);
                results->setCurrentIndex(index);results->scrollTo(index);
            });
            break;
        }
    }
    void originals(const QModelIndex &parent,QList<QPersistentModelIndex> &out)const{
        for(int row=0;row<commands->rowCount(parent);++row){
            const auto child=commands->index(row,0,parent);
            if(child.data(presentationRole).toBool())continue;
            if(commands->hasChildren(child))originals(child,out);
            else if(!shortLabel(child.data().toString()).isEmpty() && child.data(recordRole).isValid())out.append(child);
        }
    }
    static QStandardItem *category(QStandardItem *prototype,const QString &title,const QString &key){
        auto *item=prototype?prototype->clone():new QStandardItem;
        if(prototype){
            const auto old=prototype->data(categoryRole).toString();
            const auto roles=prototype->model()->itemData(prototype->index());
            for(auto it=roles.cbegin();it!=roles.cend();++it)
                if(it.key()>=Qt::UserRole && it.value().userType()==QMetaType::QString && !old.isEmpty() && it.value().toString()==old)
                    item->setData(key,it.key());
        }
        item->setText(title);item->setData(key,categoryRole);item->setData(true,presentationRole);
        return item;
    }
    static void removeOrphans(QStandardItemModel *model,const QModelIndex &parent){
        for(int row=model->rowCount(parent)-1;row>=0;--row){
            const auto child=model->index(row,0,parent);
            if(child.data(presentationRole).toBool())model->removeRow(row,parent);
            else removeOrphans(model,child);
        }
    }
    void rebuild(){
        if(changing || !commands || !categories || !results)return;
        QList<QPersistentModelIndex> rows;originals({},rows);
        if(rows.isEmpty()){
            changing=true;
            for(const auto &alias:aliases)if(alias.presentation.isValid())commands->removeRow(alias.presentation.row(),alias.presentation.parent());
            aliases.clear();changing=false;return;
        }
        if(rows.size()==aliases.size() && std::all_of(aliases.cbegin(),aliases.cend(),[](const Alias &a){return a.original.isValid() && a.presentation.isValid();})){
            hideOriginals();return;
        }
        const QPersistentModelIndex nav=find(categories,"OpenGate UI");
        if(!nav.isValid())return;
        changing=true;
        if(aliases.isEmpty()){
            removeOrphans(commands,{});
            removeOrphans(categories,{});
        }
        // Remove only the presentation rows created by this object.
        for(const auto &alias:aliases)if(alias.presentation.isValid())commands->removeRow(alias.presentation.row(),alias.presentation.parent());
        aliases.clear();
        const QString speedKey="openGateSpeedEditor";
        QPersistentModelIndex open=find(commands,"OpenGate UI");
        if(!open.isValid()){
            auto *group=category(nullptr,"OpenGate UI",nav.data(categoryRole).toString());
            commands->appendRow({group,new QStandardItem});open=group->index();
        }
        QPersistentModelIndex speed=find(commands,"Speed Editor");
        if(!speed.isValid()){
            auto *group=category(commands->itemFromIndex(open),"Speed Editor",speedKey);
            commands->insertRow(open.row()+1,{group,new QStandardItem});speed=group->index();
        }
        if(!find(categories,"Speed Editor").isValid()){
            auto *group=category(categories->itemFromIndex(nav),"Speed Editor",speedKey);
            auto *parent=nav.parent().isValid()?categories->itemFromIndex(nav.parent()):categories->invisibleRootItem();
            parent->insertRow(nav.row()+1,group);
        }
        for(const auto &original:rows){
            if(!original.isValid())continue;
            const auto name=original.data().toString();
            const auto target=name.startsWith("OpenGate - Speed Editor - ")?speed:open;
            auto *group=commands->itemFromIndex(target);
            QList<QStandardItem *> cells;
            for(int column=0;column<commands->columnCount();++column){
                auto *item=commands->itemFromIndex(original.sibling(original.row(),column));
                cells.append(item?item->clone():new QStandardItem);
            }
            cells.first()->setText(shortLabel(name));cells.first()->setData(true,presentationRole);
            group->appendRow(cells);aliases.append({original,cells.first()->index()});
        }
        changing=false;hideOriginals();
        logEvent("keyboard.native.command-categories",{{"aliases",aliases.size()},{"speed_editor",true},{"open_gate_ui",true}});
    }
    void hideOriginals(){
        if(changing || !results)return;
        for(const auto &alias:aliases){
            const auto index=mapToView(results->model(),alias.original);
            if(index.isValid())results->setRowHidden(index.row(),index.parent(),alias.presentation.isValid());
        }
    }
};
}
