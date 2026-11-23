// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativecommands.h"
#include <QAbstractProxyModel>
#include <QHash>
#include <QPersistentModelIndex>
#include <QSize>
#include <limits>

namespace Unbound {
// Read-only union of a borrowed native command tree and recovered Speed Editor
// operations. Native values and identity remain owned by the original model.
class DeviceNativeCommandModel : public QAbstractProxyModel {
public:
    explicit DeviceNativeCommandModel(QObject *owner=nullptr):QAbstractProxyModel(owner) {}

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
        if(!index.isValid() || index.model()!=this || isOwn(index))return {};
        const auto source=sourceIndexes.value(index.internalId());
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
            if(row==nativeRootRows())return createIndex(row,column,rootId);
            const auto mapped=mapFromSource(sourceModel()->index(row,0));
            return createIndex(row,column,mapped.internalId());
        }
        if(parent.internalId()==rootId)return createIndex(row,column,rootId-1-quintptr(row));
        const auto mapped=mapFromSource(sourceModel()->index(row,0,mapToSource(parent)));
        return createIndex(row,column,mapped.internalId());
    }
    QModelIndex parent(const QModelIndex &index) const override {
        if(!index.isValid() || index.model()!=this)return {};
        if(index.internalId()==rootId)return {};
        if(isOwn(index))return createIndex(nativeRootRows(),0,rootId);
        return mapFromSource(sourceIndexes.value(index.internalId()).parent());
    }
    int rowCount(const QModelIndex &parent={}) const override {
        if(parent.isValid() && (parent.model()!=this || parent.column()!=0))return 0;
        if(!parent.isValid())return nativeRootRows()+1;
        if(parent.internalId()==rootId)return SpeedEditorNativeCommands::entries().size();
        if(isOwn(parent))return 0;
        const auto source=mapToSource(parent);
        return source.isValid()?sourceModel()->rowCount(source):0;
    }
    int columnCount(const QModelIndex &parent={}) const override {
        if(parent.isValid() && (parent.model()!=this || parent.column()!=0))return 0;
        if(!parent.isValid() || isOwn(parent))return qMax(2,sourceModel()?sourceModel()->columnCount():0);
        const auto source=mapToSource(parent);
        return source.isValid()?qMax(2,sourceModel()->columnCount(source)):0;
    }
    bool hasChildren(const QModelIndex &parent={}) const override {return rowCount(parent)>0;}
    QVariant data(const QModelIndex &index,int role=Qt::DisplayRole) const override {
        if(!index.isValid() || index.model()!=this)return {};
        if(!isOwn(index))return mapToSource(index).data(role);
        if(index.internalId()==rootId)
            return index.column()==0 && (role==Qt::DisplayRole || role==Qt::EditRole)?QVariant("Speed Editor"):QVariant();
        const auto &entry=SpeedEditorNativeCommands::entries().at(index.row());
        if(role==Qt::ToolTipRole)return entry.semantics+
            (SpeedEditorNativeCommands::operationRows(entry.id,"hold").isEmpty()?QString():
             QString(" Assigning this function links Hold and both dial directions, or both directions of a dial mode. Removing it clears the linked rows together."));
        if(index.column()==0 && (role==Qt::DisplayRole || role==Qt::EditRole))return entry.name;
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
        if(isOwn(index))return Qt::ItemIsEnabled|Qt::ItemIsSelectable;
        return sourceModel()->flags(sourceIndexes.value(index.internalId())) &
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
        if(!index.isValid() || index.model()!=this || !isOwn(index) || index.internalId()==rootId)return {};
        return SpeedEditorNativeCommands::entries().at(index.row()).id;
    }
    QString ownLabel(const QString &id) const {return SpeedEditorNativeCommands::label(id);}
    bool accepts(const QString &id,const QString &gesture) const {return SpeedEditorNativeCommands::accepts(id,gesture);}

private:
    static constexpr quintptr rootId=std::numeric_limits<quintptr>::max();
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
    void finishReset() {if(resetDepth && --resetDepth==0)endResetModel();}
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
