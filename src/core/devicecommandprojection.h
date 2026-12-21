// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandcatalog.h"
#include "devicenativecommandmodel.h"
#include "speededitorprofile.h"
#include <QJsonObject>
#include <QSortFilterProxyModel>

namespace Unbound {
// Read-only projection of native commands with device assignment labels/filters.
// Keyboard bindings and native source rows are never edited.
class DeviceCommandProjection : public QSortFilterProxyModel {
public:
    explicit DeviceCommandProjection(bool categories,QObject *owner,NativeCommandCatalog *catalog=nullptr)
        :QSortFilterProxyModel(owner),categories(categories),catalog(catalog) {
        setFilterCaseSensitivity(Qt::CaseInsensitive);setFilterKeyColumn(0);setRecursiveFilteringEnabled(true);
    }
    QString commandIdentity(const QModelIndex &index) const {
        return sourceIdentity(mapToSource(index.sibling(index.row(),0)));
    }
    static constexpr int AssignmentLabelsRole=Qt::UserRole+71;
    void setProfile(const QJsonObject &profile) {
        QHash<QString,QStringList> labels;
        const auto controls=profile["controls"].toObject();
        visitSpeedEditorControls([&](QString id,QString legend,QString,SpeedEditorTone,qreal,qreal,qreal=1.,qreal=1.){
            const auto control=controls[id].toObject();
            const auto append=[&](const QJsonObject &gestures,const QString &layer){
                for(auto it=gestures.begin();it!=gestures.end();++it) {
                    const auto command=it.value().toObject()["command"].toString();
                    if(command.isEmpty())continue;
                    labels[command].append(legend.simplified()+" · "+SpeedEditorProfile::gestureLabel(it.key())+layer);
                }
            };
            append(control["gestures"].toObject(),control["behavior"]=="modifier"?" (inactive)":"");
            const auto contexts=control["contexts"].toObject();
            for(auto context=contexts.begin();context!=contexts.end();++context) {
                const auto local=context.value().toObject();
                append(local["gestures"].toObject()," · "+context.key());
                const auto modified=local["modifiers"].toObject();
                for(auto layer=modified.begin();layer!=modified.end();++layer)
                    append(layer.value().toObject()," · "+context.key()+" · while "+speedEditorControlName(layer.key())+" held"+
                        (controls[layer.key()].toObject()["behavior"]=="modifier" && control["behavior"]!="modifier"?"":" (inactive)"));
            }
            const auto layers=control["modifiers"].toObject();
            for(auto layer=layers.begin();layer!=layers.end();++layer)append(layer.value().toObject(),
                " · while "+speedEditorControlName(layer.key())+" held"+
                (controls[layer.key()].toObject()["behavior"]=="modifier" && control["behavior"]!="modifier"?"":" (inactive)"));
        });
        setAssignments(std::move(labels));
    }
    void setAssignments(QHash<QString,QStringList> labels) {
        if(assignments==labels)return;
        assignments=std::move(labels);
        if(assignmentFilter)invalidateFilter();
        else emitAssignmentChanges({});
    }
    void setAssignmentFilter(int filter) {assignmentFilter=filter;invalidateFilter();}
    void catalogChanged() {invalidate();}
    QVariant data(const QModelIndex &index,int role=Qt::DisplayRole) const override {
        if(index.column()==0 && role==Qt::ToolTipRole && catalog) {
            const auto source=mapToSource(index);const auto id=sourceIdentity(source);
            if(!id.isEmpty())return catalog->context(id).label+" · "+source.data().toString()+"\n"+source.data(Qt::ToolTipRole).toString();
        }
        if(index.column()==1 && role==AssignmentLabelsRole && !categories)return assignments.value(commandIdentity(index));
        if(index.column()>0 && (role==Qt::DisplayRole || role==Qt::EditRole || role==Qt::ToolTipRole)) {
            if(categories || !catalog)return {};
            const auto source=mapToSource(index.sibling(index.row(),0));
            return assignments.value(sourceIdentity(source)).join(", ");
        }
        return QSortFilterProxyModel::data(index,role);
    }
    QVariant headerData(int section,Qt::Orientation orientation,int role=Qt::DisplayRole) const override {
        if(orientation==Qt::Horizontal && role==Qt::DisplayRole)
            return section==0?QVariant(categories?"All Commands":"Command"):QVariant("Assignment");
        return QSortFilterProxyModel::headerData(section,orientation,role);
    }
    Qt::ItemFlags flags(const QModelIndex &index) const override {
        return QSortFilterProxyModel::flags(index)&~(Qt::ItemIsEditable|Qt::ItemIsDragEnabled|Qt::ItemIsDropEnabled|Qt::ItemIsUserCheckable);
    }
protected:
    bool filterAcceptsRow(int row,const QModelIndex &parent) const override {
        const auto index=sourceModel()->index(row,0,parent);
        if(auto *combined=dynamic_cast<DeviceNativeCommandModel *>(sourceModel()))if(combined->originalOpenGate(index))return false;
        if(categories)return sourceModel()->hasChildren(index);
        bool matches=QSortFilterProxyModel::filterAcceptsRow(row,parent);
        // Searching a category also reveals its descendants, including the
        // recovered Speed Editor operations.
        for(auto ancestor=parent;!matches && ancestor.isValid();ancestor=ancestor.parent())
            matches=QSortFilterProxyModel::filterAcceptsRow(ancestor.row(),ancestor.parent());
        if(!matches)return false;
        if(!assignmentFilter)return true;
        if(sourceModel()->hasChildren(index))return false; // recursive filtering keeps matching descendants
        const bool assigned=catalog && assignments.contains(sourceIdentity(index));
        return assignmentFilter==1?assigned:!assigned;
    }
private:
    void emitAssignmentChanges(const QModelIndex &parent) {
        const int count=rowCount(parent);if(!count || columnCount(parent)<2)return;
        emit dataChanged(index(0,1,parent),index(count-1,1,parent),{Qt::DisplayRole,Qt::ToolTipRole,AssignmentLabelsRole});
        for(int row=0;row<count;++row){const auto child=index(row,0,parent);if(hasChildren(child))emitAssignmentChanges(child);}
    }
    QString sourceIdentity(QModelIndex source) const {
        if(auto combined=dynamic_cast<const DeviceNativeCommandModel *>(source.model())) {
            const auto id=combined->ownIdentity(source);if(!id.isEmpty())return id;
            source=combined->mapToSource(source);
        }
        return catalog?catalog->identity(source):QString();
    }
    bool categories;
    NativeCommandCatalog *catalog;
    int assignmentFilter=0;
    QHash<QString,QStringList> assignments;
};
}
