// SPDX-License-Identifier: MIT
#pragma once
#include "nativecommandcatalog.h"
#include "speededitorcontrols.h"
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
    void setProfile(const QJsonObject &profile) {
        assignments.clear();
        const auto controls=profile["controls"].toObject();
        visitSpeedEditorControls([&](QString id,QString legend,QString,SpeedEditorTone,qreal,qreal,qreal=1.,qreal=1.){
            const auto gestures=controls[id].toObject()["gestures"].toObject();
            for(auto it=gestures.begin();it!=gestures.end();++it) {
                const auto command=it.value().toObject()["command"].toString();
                if(command.isEmpty())continue;
                const QHash<QString,QString> names{{"press","Single press"},{"double_press","Double press"},
                    {"hold","Hold"},{"hold_left","Hold + dial left"},{"hold_right","Hold + dial right"},
                    {"left","Dial left"},{"right","Dial right"}};
                assignments[command].append(legend.simplified()+" · "+names.value(it.key(),it.key()));
            }
        });
        invalidate();
    }
    void setAssignmentFilter(int filter) {assignmentFilter=filter;invalidateFilter();}
    void catalogChanged() {invalidate();}
    QVariant data(const QModelIndex &index,int role=Qt::DisplayRole) const override {
        if(index.column()>0 && (role==Qt::DisplayRole || role==Qt::EditRole || role==Qt::ToolTipRole)) {
            if(categories || !catalog)return {};
            const auto source=mapToSource(index.sibling(index.row(),0));
            return assignments.value(catalog->identity(source)).join(", ");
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
        if(categories)return sourceModel()->hasChildren(index);
        if(!QSortFilterProxyModel::filterAcceptsRow(row,parent))return false;
        if(!assignmentFilter)return true;
        if(sourceModel()->hasChildren(index))return false; // recursive filtering keeps matching descendants
        const bool assigned=catalog && assignments.contains(catalog->identity(index));
        return assignmentFilter==1?assigned:!assigned;
    }
private:
    bool categories;
    NativeCommandCatalog *catalog;
    int assignmentFilter=0;
    QHash<QString,QStringList> assignments;
};
}
