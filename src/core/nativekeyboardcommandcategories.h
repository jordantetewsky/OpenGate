// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandmodel.h"
#include "gesturespeedkeyeditor.h"
#include "opengatecommandlabels.h"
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
        QTreeView *results=nullptr,*navigation=nullptr;
        QStandardItemModel *categories=nullptr;
        for(auto *view:host->findChildren<QTreeView *>()) {
            auto *model=source(view->model());
            if(!model)continue;
            if(model==commands){if(results)return;results=view;continue;}
            auto *items=qobject_cast<QStandardItemModel *>(model);
            if(items && (find(items,"OpenGate UI").isValid() || find(items,OpenGateCommandLabels::panels).isValid())){
                if(navigation)return;
                navigation=view;
                categories=items;
            }
        }
        if(!results || !navigation || !categories || !commands)return;
        auto *groups=new NativeKeyboardCommandCategories(host,commands,categories,results,navigation);
        if(draft && profile && changed)
            groups->speedKey=new GestureSpeedKeyEditor(groups,*draft,std::move(profile),std::move(changed));
        groups->rebuild();
    }
private:
    struct Alias {QPersistentModelIndex original,presentation;};
    QPointer<QStandardItemModel> commands,categories;
    QPointer<QTreeView> results,navigation;
    QPointer<QLineEdit> search;
    GestureSpeedKeyEditor *speedKey=nullptr;
    QPersistentModelIndex speedRow;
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
    NativeKeyboardCommandCategories(QWidget *host,QStandardItemModel *commands,QStandardItemModel *categories,QTreeView *results,QTreeView *navigation)
        :QObject(host),commands(commands),categories(categories),results(results),navigation(navigation){
        setObjectName("openGateNativeKeyboardCategories");refresh.setSingleShot(true);
        for(auto *field:host->findChildren<QLineEdit *>()) {
            if(results->isAncestorOf(field) || navigation->isAncestorOf(field))continue;
            if(search){search.clear();break;}
            search=field;
        }
        if(search)connect(search,&QLineEdit::textChanged,this,[this]{updateResults();});
        if(navigation->selectionModel())connect(navigation->selectionModel(),&QItemSelectionModel::currentChanged,
                                                this,[this]{updateResults();});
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
            connect(results->model(),&QAbstractItemModel::modelReset,this,queue);
            connect(results->model(),&QAbstractItemModel::rowsInserted,this,[this]{hideOriginals();});
        }
        if(results->selectionModel())connect(results->selectionModel(),&QItemSelectionModel::currentChanged,this,
            [this](const QModelIndex &current){if(!changing)revealPresentation(current);});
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
            else if(!OpenGateCommandLabels::group(child.data().toString()).isEmpty() && child.data(recordRole).isValid())out.append(child);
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
        if(rows.size()==aliases.size() && (!speedKey || speedRow.isValid()) && find(categories,OpenGateCommandLabels::commands).isValid() &&
           std::all_of(aliases.cbegin(),aliases.cend(),[](const Alias &a){return a.original.isValid() && a.presentation.isValid();})){
            updateResults();
            return;
        }
        using OpenGateCommandLabels::panels;
        using OpenGateCommandLabels::speed;
        auto nav=find(categories,"OpenGate UI");
        if(!nav.isValid())nav=find(categories,panels);
        if(!nav.isValid())return;
        changing=true;
        if(aliases.isEmpty() && !speedRow.isValid()){
            removeOrphans(this->commands,{});
            removeOrphans(categories,{});
        }
        for(const auto &alias:aliases)if(alias.presentation.isValid())this->commands->removeRow(alias.presentation.row(),alias.presentation.parent());
        aliases.clear();
        auto panel=find(this->commands,"OpenGate UI");
        if(!panel.isValid())panel=find(this->commands,panels);
        if(!panel.isValid()){
            auto *item=category(nullptr,panels,nav.data(categoryRole).toString());
            this->commands->appendRow({item,new QStandardItem});
            panel=item->index();
        }
        auto *panelItem=this->commands->itemFromIndex(panel);
        auto *navItem=categories->itemFromIndex(nav);
        panelItem->setText(panels);
        navItem->setText(panels);
        auto *parent=navItem->parent()?navItem->parent():categories->invisibleRootItem();
        const auto sibling=[&](const QString &title,const QString &id,int offset){
            auto index=find(this->commands,title);
            if(!index.isValid()){
                auto *item=category(panelItem,title,id);
                this->commands->insertRow(panelItem->row()+offset,{item,new QStandardItem});
                index=item->index();
            }
            if(!find(categories,title).isValid())parent->insertRow(navItem->row()+offset,category(navItem,title,id));
            return this->commands->itemFromIndex(index);
        };
        auto *general=sibling(OpenGateCommandLabels::commands,"openGateCommands",0);
        auto *speedGroup=sibling(speed,"openGateSpeedEditor",1);
        if(speedKey && !speedRow.isValid()){
            auto *name=new QStandardItem("Cycle Gesture Speed");
            name->setData(true,presentationRole);
            name->setFlags(Qt::ItemIsEnabled);
            auto *cell=new QStandardItem;
            cell->setFlags(Qt::ItemIsEnabled);
            cell->setToolTip(tr("Tap during a jog or drag to cycle Fine, Normal and Fast. Click to assign, Delete to clear, Escape to cancel."));
            general->appendRow({name,cell});
            speedRow=name->index();
        }
        for(const auto &original:rows){
            if(!original.isValid())continue;
            const auto name=original.data().toString();
            const auto group=OpenGateCommandLabels::group(name);
            auto *target=group==speed?speedGroup:group==panels?panelItem:general;
            QList<QStandardItem *> cells;
            for(int column=0;column<this->commands->columnCount();++column){
                auto *item=this->commands->itemFromIndex(original.sibling(original.row(),column));
                cells.append(item?item->clone():new QStandardItem);
            }
            cells.first()->setText(OpenGateCommandLabels::label(name));
            cells.first()->setData(true,presentationRole);
            target->appendRow(cells);
            aliases.append({original,cells.first()->index()});
        }
        changing=false;
        updateResults();
    }
    void updateResults(){
        if(changing || !results || !navigation)return;
        changing=true;
        const auto query=search?search->text().trimmed():QString{};
        QString normalized=query.toLower();
        normalized.remove(' ');
        const bool brand=normalized.startsWith("opengate");
        const auto selected=navigation->currentIndex().data().toString();
        const auto visible=[&](const QString &group,const QString &label){
            if(query.isEmpty())return selected.isEmpty() || selected=="All Commands" ||
                                      selected=="Application" || selected==group;
            return label.contains(query,Qt::CaseInsensitive) || group.contains(query,Qt::CaseInsensitive) ||
                   (brand && ("opengate"+label.toLower().remove(' ')).startsWith(normalized));
        };
        for(const auto &alias:aliases){
            if(!alias.original.isValid() || !alias.presentation.isValid())continue;
            const auto name=alias.original.data().toString();
            const auto label=OpenGateCommandLabels::label(name);
            const auto group=OpenGateCommandLabels::group(name);
            auto *item=commands->itemFromIndex(alias.presentation);
            const auto title=brand?"OpenGate - "+label:label;
            if(item->text()!=title)item->setText(title);
            const auto index=mapToView(results->model(),alias.presentation);
            if(index.isValid())results->setRowHidden(index.row(),index.parent(),!visible(group,label));
        }
        if(speedKey && speedRow.isValid()){
            auto *item=commands->itemFromIndex(speedRow);
            const QString title=brand?"OpenGate - Cycle Gesture Speed":
                                query.compare("toggle",Qt::CaseInsensitive)==0?"Toggle Gesture Speed":"Cycle Gesture Speed";
            if(item->text()!=title)item->setText(title);
            const auto index=mapToView(results->model(),speedRow);
            if(index.isValid()){
                const bool show=visible(OpenGateCommandLabels::commands,"Cycle Gesture Speed") ||
                                (!query.isEmpty() && QString("Toggle Gesture Speed").contains(query,Qt::CaseInsensitive));
                results->setRowHidden(index.row(),index.parent(),!show);
                if(show){
                    if(!query.isEmpty() || selected==OpenGateCommandLabels::commands)results->expand(index.parent());
                    speedKey->present(results,index);
                } else speedKey->cancel();
            }
        }
        changing=false;
        hideOriginals();
    }
    void hideOriginals(){
        if(changing || !results)return;
        for(const auto &alias:aliases){
            const auto index=mapToView(results->model(),alias.original);
            if(index.isValid())results->setRowHidden(index.row(),index.parent(),mapToView(results->model(),alias.presentation).isValid());
        }
    }
};
}
