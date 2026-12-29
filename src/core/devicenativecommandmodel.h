// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativecommands.h"
#include "opengatecommandlabels.h"
#include <QAbstractProxyModel>
#include <QHash>
#include <QPersistentModelIndex>
#include <QSize>
#include <limits>

namespace Unbound {
// Read-only union of a borrowed native command tree, optional device commands
// and recovered Speed Editor operations. The source owns all native identities.
class DeviceNativeCommandModel : public QAbstractProxyModel {
public:
    using DeviceCommands=QVector<QPair<QString,QString>>;
    explicit DeviceNativeCommandModel(QObject *owner=nullptr,DeviceCommands actions={})
        :QAbstractProxyModel(owner),deviceActions(std::move(actions)) {}

    void setSourceModel(QAbstractItemModel *source) override {
        if(source==sourceModel())return;
        startReset();
        for(const auto &connection:connections)disconnect(connection);
        connections.clear();
        QAbstractProxyModel::setSourceModel(source);
        if(source)observe(source);
        finishReset();
    }
    QModelIndex mapToSource(const QModelIndex &index) const override {
        if(!index.isValid() || index.model()!=this || isOwn(index) || isGroup(index))return {};
        const auto source=isPanel(index)?panelRows.value(index.row()):
                          isOpenGateAlias(index)?openGateRows.value(index.row()):sourceIndexes.value(index.internalId());
        return source.sibling(source.row(),index.column());
    }
    QModelIndex mapFromSource(const QModelIndex &source) const override {
        if(!source.isValid() || source.model()!=sourceModel())return {};
        const QPersistentModelIndex persistent(source.sibling(source.row(),0));
        auto found=proxyIds.constFind(persistent);
        quintptr id;
        if(found==proxyIds.cend()) {
            id=nextId++;
            proxyIds.insert(persistent,id);
            sourceIndexes.insert(id,persistent);
        } else id=found.value();
        return createIndex(source.row(),source.column(),id);
    }
    QModelIndex index(int row,int column,const QModelIndex &parent={}) const override {
        if(row<0 || column<0 || column>=columnCount(parent) || row>=rowCount(parent))return {};
        if(!parent.isValid()) {
            if(row==nativeRootRows() && openGateCount())return createIndex(row,column,openGateId);
            if(!panelRows.isEmpty() && row==panelRootRow())return createIndex(row,column,panelId);
            if(row==speedRootRow())return createIndex(row,column,rootId);
            const auto mapped=mapFromSource(sourceModel()->index(row,0));
            return createIndex(row,column,mapped.internalId());
        }
        if(parent.internalId()==rootId)return createIndex(row,column,rootId-1-quintptr(row));
        if(isGroup(parent))return createIndex(row,column,parent.internalId()-1-quintptr(row));
        const auto mapped=mapFromSource(sourceModel()->index(row,0,mapToSource(parent)));
        return createIndex(row,column,mapped.internalId());
    }
    QModelIndex parent(const QModelIndex &index) const override {
        if(!index.isValid() || index.model()!=this)return {};
        if(index.internalId()==rootId || isGroup(index))return {};
        if(isOwn(index))return createIndex(speedRootRow(),0,rootId);
        if(isPanel(index))return createIndex(panelRootRow(),0,panelId);
        if(isOpenGateAlias(index))return createIndex(nativeRootRows(),0,openGateId);
        return mapFromSource(sourceIndexes.value(index.internalId()).parent());
    }
    int rowCount(const QModelIndex &parent={}) const override {
        if(parent.isValid() && (parent.model()!=this || parent.column()!=0))return 0;
        if(!parent.isValid())return speedRootRow()+(sourceModel() || deviceActions.isEmpty()?1:0);
        if(parent.internalId()==rootId)return SpeedEditorNativeCommands::entries().size();
        if(isGroup(parent))return parent.internalId()==panelId?panelRows.size():openGateCount();
        if(isOpenGateAlias(parent))return 0;
        if(isOwn(parent))return 0;
        const auto source=mapToSource(parent);
        return source.isValid()?sourceModel()->rowCount(source):0;
    }
    int columnCount(const QModelIndex &parent={}) const override {
        if(parent.isValid() && (parent.model()!=this || parent.column()!=0))return 0;
        if(!parent.isValid() || isOwn(parent) || isGroup(parent) || isOpenGateAlias(parent))return qMax(2,sourceModel()?sourceModel()->columnCount():0);
        const auto source=mapToSource(parent);
        return source.isValid()?qMax(2,sourceModel()->columnCount(source)):0;
    }
    bool hasChildren(const QModelIndex &parent={}) const override {return rowCount(parent)>0;}
    QVariant data(const QModelIndex &index,int role=Qt::DisplayRole) const override {
        if(!index.isValid() || index.model()!=this)return {};
        if(isGroup(index)) {
            if(index.column()!=0 || (role!=Qt::DisplayRole && role!=Qt::EditRole))return {};
            return index.internalId()==panelId?OpenGateCommandLabels::panels:OpenGateCommandLabels::commands;
        }
        if(isDeviceAction(index))
            return index.column()==0 && (role==Qt::DisplayRole || role==Qt::EditRole)?QVariant(deviceAction(index).second):QVariant();
        if(!isOwn(index)){
            const auto value=mapToSource(index).data(role);
            if(index.column()==0 && role==Qt::DisplayRole)return OpenGateCommandLabels::label(value.toString());
            return value;
        }
        if(index.internalId()==rootId)
            return index.column()==0 && (role==Qt::DisplayRole || role==Qt::EditRole)?QVariant("Speed Editor"):QVariant();
        const auto &entry=SpeedEditorNativeCommands::entries().at(index.row());
        if(role==Qt::ToolTipRole)return entry.semantics;
        if(index.column()==0 && (role==Qt::DisplayRole || role==Qt::EditRole)){
            if(entry.id=="speed-editor.native.move")return "Drag Selected Clips";
            if(entry.id=="speed-editor.native.jog")return "Timeline Jog";
            return entry.name;
        }
        return {};
    }
    QVariant headerData(int section,Qt::Orientation orientation,int role=Qt::DisplayRole) const override {
        return sourceModel()?sourceModel()->headerData(section,orientation,role):QVariant();
    }
    QMap<int,QVariant> itemData(const QModelIndex &index) const override {
        return QAbstractItemModel::itemData(index);
    }
    QModelIndex buddy(const QModelIndex &index) const override {return index;}
    QSize span(const QModelIndex &) const override {return QSize(1,1);}
    Qt::ItemFlags flags(const QModelIndex &index) const override {
        if(!index.isValid() || index.model()!=this)return Qt::NoItemFlags;
        if(isOwn(index) || isGroup(index) || isDeviceAction(index))return Qt::ItemIsEnabled|Qt::ItemIsSelectable;
        return sourceModel()->flags(mapToSource(index)) &
            ~(Qt::ItemIsEditable|Qt::ItemIsDragEnabled|Qt::ItemIsDropEnabled|Qt::ItemIsUserCheckable);
    }
    bool setData(const QModelIndex &,const QVariant &,int=Qt::EditRole) override {return false;}
    bool setHeaderData(int,Qt::Orientation,const QVariant &,int=Qt::EditRole) override {return false;}
    bool canDropMimeData(const QMimeData *,Qt::DropAction,int,int,const QModelIndex &) const override {return false;}
    bool dropMimeData(const QMimeData *,Qt::DropAction,int,int,const QModelIndex &) override {return false;}
    bool canFetchMore(const QModelIndex &) const override {return false;}
    void fetchMore(const QModelIndex &) override {}
    void sort(int,Qt::SortOrder=Qt::AscendingOrder) override {}
    bool submit() override {return false;}
    void revert() override {}
    Qt::DropActions supportedDropActions() const override {return Qt::IgnoreAction;}
    Qt::DropActions supportedDragActions() const override {return Qt::IgnoreAction;}

    QString ownIdentity(const QModelIndex &index) const {
        if(isDeviceAction(index))return deviceAction(index).first;
        if(!index.isValid() || index.model()!=this || !isOwn(index) || index.internalId()==rootId)return {};
        return SpeedEditorNativeCommands::entries().at(index.row()).id;
    }
    QModelIndex speedEditorRoot()const{return sourceModel() || deviceActions.isEmpty()?index(rowCount()-1,0):QModelIndex{};}
    QModelIndex deviceCommand(const QString &id)const {
        for(int i=0;i<deviceActions.size();++i)
            if(deviceActions.at(i).first==id)return index(openGateRows.size()+i,0,index(nativeRootRows(),0));
        return {};
    }
    bool hasDeviceCommands()const{return !deviceActions.isEmpty();}
    QModelIndex preferredSource(const QModelIndex &source)const {
        const auto item=source.sibling(source.row(),0);
        const auto command=openGateRows.indexOf(item);
        if(command>=0)return index(command,source.column(),index(nativeRootRows(),0));
        const auto panel=panelRows.indexOf(item);
        if(panel>=0)return index(panel,source.column(),index(panelRootRow(),0));
        return mapFromSource(source);
    }
    bool originalOpenGate(const QModelIndex &index)const{return !isOpenGateAlias(index) && mapToSource(index).data().toString().startsWith("OpenGate - ");}
    QString ownLabel(const QString &id) const {
        for(const auto &action:deviceActions)if(action.first==id)return action.second;
        if(id=="speed-editor.native.move")return "Drag Selected Clips";
        if(id=="speed-editor.native.jog")return "Timeline Jog";
        return SpeedEditorNativeCommands::label(id);
    }
    bool accepts(const QString &id,const QString &gesture) const {return SpeedEditorNativeCommands::accepts(id,gesture);}

private:
    static constexpr quintptr rootId=std::numeric_limits<quintptr>::max();
    static constexpr quintptr openGateId=rootId-1000;
    static constexpr quintptr panelId=openGateId-100000;
    QList<QPersistentModelIndex> openGateRows,panelRows;
    const DeviceCommands deviceActions;
    int openGateCount()const{return openGateRows.size()+deviceActions.size();}
    int panelRootRow()const{return nativeRootRows()+(openGateCount()?1:0);}
    int speedRootRow()const{return panelRootRow()+(panelRows.isEmpty()?0:1);}
    static bool isGroup(const QModelIndex &index) {
        return index.internalId()==openGateId || index.internalId()==panelId;
    }
    bool isPanel(const QModelIndex &index)const {
        return index.isValid() && index.internalId()<panelId && index.internalId()>=panelId-quintptr(panelRows.size());
    }
    bool isOpenGateAlias(const QModelIndex &index)const {
        return isPanel(index) || (index.isValid() && index.internalId()<openGateId &&
                                  index.internalId()>=openGateId-quintptr(openGateCount()));
    }
    bool isDeviceAction(const QModelIndex &index)const {
        return index.model()==this && isOpenGateAlias(index) && !isPanel(index) && index.row()>=openGateRows.size();
    }
    const QPair<QString,QString> &deviceAction(const QModelIndex &index)const {
        return deviceActions.at(index.row()-openGateRows.size());
    }
    void collectOpenGate(const QModelIndex &parent={}) {
        if(!sourceModel())return;
        for(int row=0;row<sourceModel()->rowCount(parent);++row) {
            const auto child=sourceModel()->index(row,0,parent);
            if(child.data(Qt::UserRole+700).toBool())continue;
            if(sourceModel()->hasChildren(child)) {
                collectOpenGate(child);
                continue;
            }
            const auto group=OpenGateCommandLabels::group(child.data().toString());
            if(group==OpenGateCommandLabels::commands)openGateRows.append(child);
            else if(group==OpenGateCommandLabels::panels)panelRows.append(child);
        }
    }
    mutable quintptr nextId=1;
    mutable QHash<QPersistentModelIndex,quintptr> proxyIds;
    mutable QHash<quintptr,QPersistentModelIndex> sourceIndexes;
    QVector<QMetaObject::Connection> connections;
    int resetDepth=0;
    bool isOwn(const QModelIndex &index) const {
        return index.internalId()>=rootId-quintptr(SpeedEditorNativeCommands::entries().size());
    }
    int nativeRootRows() const {return sourceModel()?sourceModel()->rowCount():0;}
    void startReset() {
        if(resetDepth++==0) {
            beginResetModel();
            proxyIds.clear();sourceIndexes.clear();nextId=1;
        }
    }
    void finishReset() {if(resetDepth && --resetDepth==0){openGateRows.clear();panelRows.clear();collectOpenGate();endResetModel();}}
    void observe(QAbstractItemModel *source) {
        // Appending a root changes row coordinates when source roots move or
        // disappear. A reset intentionally invalidates all proxy selections at
        // these boundaries rather than retaining misleading source identities.
        const auto before=[this]{startReset();};
        const auto after=[this]{finishReset();};
        connections.append(connect(source,&QAbstractItemModel::modelAboutToBeReset,this,before));
        connections.append(connect(source,&QAbstractItemModel::modelReset,this,after));
        connections.append(connect(source,&QAbstractItemModel::rowsAboutToBeInserted,this,before));
        connections.append(connect(source,&QAbstractItemModel::rowsInserted,this,after));
        connections.append(connect(source,&QAbstractItemModel::rowsAboutToBeRemoved,this,before));
        connections.append(connect(source,&QAbstractItemModel::rowsRemoved,this,after));
        connections.append(connect(source,&QAbstractItemModel::rowsAboutToBeMoved,this,before));
        connections.append(connect(source,&QAbstractItemModel::rowsMoved,this,after));
        connections.append(connect(source,&QAbstractItemModel::columnsAboutToBeInserted,this,before));
        connections.append(connect(source,&QAbstractItemModel::columnsInserted,this,after));
        connections.append(connect(source,&QAbstractItemModel::columnsAboutToBeRemoved,this,before));
        connections.append(connect(source,&QAbstractItemModel::columnsRemoved,this,after));
        connections.append(connect(source,&QAbstractItemModel::columnsAboutToBeMoved,this,before));
        connections.append(connect(source,&QAbstractItemModel::columnsMoved,this,after));
        connections.append(connect(source,&QAbstractItemModel::layoutAboutToBeChanged,this,before));
        connections.append(connect(source,&QAbstractItemModel::layoutChanged,this,after));
        connections.append(connect(source,&QAbstractItemModel::dataChanged,this,
            [this](const QModelIndex &first,const QModelIndex &last,const QVector<int> &roles){
                if(!resetDepth)emit dataChanged(mapFromSource(first),mapFromSource(last),roles);
            }));
        connections.append(connect(source,&QAbstractItemModel::headerDataChanged,this,
            [this](Qt::Orientation orientation,int first,int last){emit headerDataChanged(orientation,first,last);}));
        connections.append(connect(source,&QObject::destroyed,this,[this]{startReset();finishReset();}));
    }
};
}
