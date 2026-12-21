// SPDX-License-Identifier: MIT
#pragma once
#include "../../../src/core/devicenativecommandmodel.h"
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QStringListModel>

namespace OpenGateTest {
template<class Check> void speedEditorNativeModelChecks(Check check) {
    QStandardItemModel native;
    native.setColumnCount(2);
    auto category=new QStandardItem("Edit");
    auto command=new QStandardItem("Zoom In");
    category->appendRow({command,new QStandardItem("Keyboard 1")});
    native.appendRow({category,new QStandardItem});
    Unbound::DeviceNativeCommandModel model;
    model.setSourceModel(&native);
    auto hardwareRoot=model.index(1,0);auto ownRoot=model.index(0,0,hardwareRoot);
    const auto sourceCommand=native.index(0,0,native.index(0,0));
    auto borrowed=model.mapFromSource(sourceCommand);
    check(model.rowCount()==2 && hardwareRoot.data()=="Hardware Panels" && model.hasChildren(ownRoot) && ownRoot.data()=="Speed Editor" &&
          model.rowCount(ownRoot)==Unbound::SpeedEditorNativeCommands::entries().size(),
          "supplemental category is appended without inserting into the native tree");
    check(native.rowCount()==1 && model.mapToSource(borrowed)==sourceCommand &&
          model.mapFromSource(model.mapToSource(borrowed))==borrowed &&
          borrowed.parent()==model.index(0,0) && !borrowed.parent().parent().isValid(),
          "borrowed native rows round-trip original indexes and retain tree ancestry");
    auto ownLeaf=model.index(0,0,ownRoot);
    const auto ownId=model.ownIdentity(ownLeaf);
    check(!ownId.isEmpty() && model.ownLabel(ownId)==ownLeaf.data() &&
          model.accepts(ownId,"press") && !model.accepts(ownId,"left") &&
          !model.mapToSource(ownLeaf).isValid() && model.ownIdentity(borrowed).isEmpty() &&
          ownLeaf.parent()==ownRoot && !model.hasChildren(ownLeaf),
          "supplemental leaves expose their own stable identity and lifecycle compatibility");
    check(model.columnCount(ownRoot)>=2 && model.index(0,1,ownRoot).parent()==ownRoot &&
          model.rowCount(model.index(1,1))==0 && !model.index(-1,0).isValid() &&
          !model.index(99,0).isValid() && !model.index(0,99).isValid(),
          "supplemental rows follow Qt tree column and index bounds");
    check(!model.setData(borrowed,"Changed") && !model.setItemData(borrowed,{{Qt::DisplayRole,"Changed"}}) &&
          !model.setHeaderData(0,Qt::Horizontal,"Changed") && !model.insertRows(0,1) &&
          !model.removeRows(0,1) && !model.submit() &&
          !(model.flags(borrowed)&Qt::ItemIsEditable) && command->text()=="Zoom In",
          "read-only wrapper rejects writes through every exposed data and row path");
    model.sort(0,Qt::DescendingOrder);
    check(native.index(0,0).data()=="Edit" && native.rowCount()==1,
          "wrapper sorting does not rearrange native command rows");
    int updates=0,resets=0;
    QObject receiver;
    QObject::connect(&model,&QAbstractItemModel::dataChanged,&receiver,
        [&](const QModelIndex &first,const QModelIndex &,const QVector<int> &){if(first==borrowed)++updates;});
    QObject::connect(&model,&QAbstractItemModel::modelReset,&receiver,[&]{++resets;});
    command->setText("Zoom Timeline In");
    check(updates==1 && borrowed.data()=="Zoom Timeline In" && model.mapToSource(borrowed)==sourceCommand,
          "native label changes propagate without cached label copies");
    QPersistentModelIndex retainedSource(sourceCommand),oldBorrowed(borrowed),oldOwn(ownLeaf);
    native.insertRow(0,new QStandardItem("File"));
    check(resets==1 && !oldBorrowed.isValid() && !oldOwn.isValid() && retainedSource.isValid() &&
          model.index(2,0).data()=="Hardware Panels" && model.mapFromSource(retainedSource).data()=="Zoom Timeline In",
          "source insertions invalidate proxy selections and preserve original source identities");
    native.removeRow(1);
    check(resets==2 && !retainedSource.isValid() && model.index(1,0).data()=="Hardware Panels" &&
          native.rowCount()==1,
          "source subtree removal clears borrowed mappings and relocates the supplemental root");
    native.clear();
    check(resets>=3 && model.rowCount()==1 && model.index(0,0).data()=="Hardware Panels" &&
          model.ownIdentity(model.index(0,0,model.speedEditorRoot()))==ownId,
          "native model reset retains the independent supplemental operations");
    native.appendRow(new QStandardItem("Zulu"));
    native.appendRow(new QStandardItem("Alpha"));
    model.sort(0);
    check(native.index(0,0).data()=="Zulu","sorting the wrapper cannot sort its borrowed source");
    QPersistentModelIndex beforeLayout(model.index(0,0));
    native.sort(0);
    check(!beforeLayout.isValid() && model.index(0,0).data()=="Alpha" &&
          model.mapToSource(model.index(1,0)).data()=="Zulu",
          "source layout changes rebuild mappings in source order");
    QPersistentModelIndex beforeColumns(model.index(2,0));
    native.setColumnCount(3);
    check(!beforeColumns.isValid() && model.columnCount()==3 && model.index(2,2).isValid(),
          "source column insertion rebuilds the supplemental tree columns");
    native.setColumnCount(1);
    check(model.columnCount()==2 && model.index(2,1).isValid(),
          "source column removal retains the device assignment column");
    QStandardItemModel singleColumn;
    auto oneRoot=new QStandardItem("One column");
    oneRoot->appendRow(new QStandardItem("One command"));
    singleColumn.appendRow(oneRoot);
    model.setSourceModel(&singleColumn);
    const int oldResets=resets;
    native.appendRow(new QStandardItem("Detached source"));
    check(resets==oldResets && model.rowCount()==2,
          "switching borrowed sources disconnects old-model structural notifications");
    const auto virtualColumn=model.index(0,1,model.index(0,0));
    check(virtualColumn.isValid() && virtualColumn.parent()==model.index(0,0) &&
          !model.mapToSource(virtualColumn).isValid() && !virtualColumn.data().isValid() &&
          model.mapToSource(virtualColumn.sibling(0,0))==singleColumn.index(0,0,singleColumn.index(0,0)),
          "assignment column is available even when the borrowed source has only one column");
    QSortFilterProxyModel projection;
    projection.setSourceModel(&model);
    projection.setRecursiveFilteringEnabled(true);
    projection.setFilterFixedString("Smart Insert");
    check(projection.rowCount()==1 && projection.index(0,0).data()=="Hardware Panels" &&
          projection.rowCount(projection.index(0,0))==1,
          "ordinary Qt recursive search finds supplemental operations without native mutations");
    QStringListModel movable({"First","Second","Third"});
    model.setSourceModel(&movable);
    QPersistentModelIndex beforeMove(model.index(0,0));
    check(movable.moveRows({},0,1,{},3) && !beforeMove.isValid() &&
          model.index(2,0).data()=="First" && model.index(3,0).data()=="Hardware Panels",
          "source row moves update native row mappings and retain the supplemental root");
    auto ephemeral=new QStandardItemModel;
    ephemeral->appendRow(new QStandardItem("Temporary"));
    model.setSourceModel(ephemeral);
    QPersistentModelIndex destroyedRow(model.index(0,0));
    delete ephemeral;
    check(!destroyedRow.isValid() && model.rowCount()==1 && model.index(0,0).data()=="Hardware Panels",
          "destroying the borrowed native model leaves a valid supplemental-only tree");
    model.setSourceModel(nullptr);
    check(model.rowCount()==1 && model.hasChildren() && model.ownLabel(ownId)=="Smart Insert",
          "supplemental operations remain available when no native model is attached");
}
}
