// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativecommandidentity.h"
#include "diagnostics.h"
#include <QPointer>
#include <QTimer>
#include <functional>

namespace Unbound {
// Owns copied command identities for one borrowed native model. Qt model changes
// invalidate the snapshot; no private native record or QAction pointer escapes.
class NativeCommandCatalog : public QObject {
public:
    using Loader=std::function<NativeCommandIdentity::Snapshot(QAbstractItemModel *)>;
    explicit NativeCommandCatalog(QObject *parent,Loader loader=NativeCommandIdentity::snapshot)
        :QObject(parent),loader(std::move(loader)) {
        rebuild.setSingleShot(true);
        connect(&rebuild,&QTimer::timeout,this,[this]{refresh();});
    }
    void bind(QAbstractItemModel *source) {
        if(model==source)return;
        rebuild.stop();
        for(const auto &connection:connections)disconnect(connection);
        connections.clear();model=source;resetting=false;clear();
        if(source) {
            const auto invalidate=[this]{clear();rebuild.start(0);if(changed)changed();};
            connections.append(connect(source,&QAbstractItemModel::modelAboutToBeReset,this,[this]{
                resetting=true;rebuild.stop();clear();if(changed)changed();
            }));
            connections.append(connect(source,&QAbstractItemModel::modelReset,this,[this,invalidate]{resetting=false;invalidate();}));
            connections.append(connect(source,&QAbstractItemModel::rowsAboutToBeRemoved,this,[this]{
                clear();if(changed)changed();
            }));
            connections.append(connect(source,&QAbstractItemModel::rowsRemoved,this,invalidate));
            connections.append(connect(source,&QAbstractItemModel::rowsInserted,this,invalidate));
            connections.append(connect(source,&QAbstractItemModel::rowsMoved,this,invalidate));
            connections.append(connect(source,&QAbstractItemModel::columnsRemoved,this,invalidate));
            connections.append(connect(source,&QAbstractItemModel::columnsInserted,this,invalidate));
            connections.append(connect(source,&QAbstractItemModel::layoutChanged,this,invalidate));
            connections.append(connect(source,&QAbstractItemModel::dataChanged,this,invalidate));
            connections.append(connect(source,&QObject::destroyed,this,[this]{
                rebuild.stop();model=nullptr;clear();if(changed)changed();
            }));
        }
        refresh();
    }
    QString identity(const QModelIndex &index) const {
        if(!index.isValid() || index.model()!=model || index.column()!=0)return {};
        return ids.value(QPersistentModelIndex(index));
    }
    QString label(const QString &id) const {return labels.value(id);}
    QModelIndex index(const QString &id) const {
        for(auto it=ids.begin();it!=ids.end();++it)if(it.value()==id && it.key().isValid())return it.key();
        return {};
    }
    NativeCommandIdentity::Context context(const QString &id) const {return contexts.value(id,{{},"Application"});}
    QList<NativeCommandIdentity::Context> scopes() const {return contextList;}
    NativeCommandIdentity::Command command(const QString &id) const {return commands.value(id);}
    QHash<QString,NativeCommandIdentity::Command> commandDescriptors() const {return commands;}
    QString status() const {return problem;}
    bool available() const {return model && problem.isEmpty() && !resetting;}
    std::function<void()> changed;
private:
    Loader loader;
    QPointer<QAbstractItemModel> model;
    QList<QMetaObject::Connection> connections;
    QHash<QPersistentModelIndex,QString> ids;
    QHash<QString,QString> labels;
    QHash<QString,NativeCommandIdentity::Context> contexts;
    QHash<QString,NativeCommandIdentity::Command> commands;
    QList<NativeCommandIdentity::Context> contextList;
    QTimer rebuild;
    bool resetting=false;
    QString problem;
    void clear() {ids.clear();labels.clear();contexts.clear();commands.clear();contextList.clear();problem="Command identities are unavailable while the catalog changes.";}
    void refresh() {
        if(resetting)return;
        clear();
        if(model) {
            const auto result=loader(model);
            problem=result.status;contexts=result.contexts;contextList=result.scopes;
            if(problem.isEmpty())for(auto it=result.ids.cbegin();it!=result.ids.cend();++it) {
                const auto index=it.key();
                if(!index.isValid() || index.model()!=model || index.column()!=0 ||
                   model->hasChildren(index) || it.value().isEmpty() ||
                   (labels.contains(it.value()) && labels.value(it.value())!=index.data().toString())) {
                    clear();problem="The native command catalog contains an invalid or ambiguous identity.";break;
                }
                if(result.commands.contains(it.value())) {
                    const auto command=result.commands.value(it.value());
                    if(command.id!=it.value() || command.nativeId.isEmpty() ||
                       command.context.id!=contexts.value(it.value()).id) {
                        clear();problem="The native command catalog contains inconsistent dispatch metadata.";break;
                    }
                    commands.insert(command.id,command);
                }
                ids.insert(index,it.value());labels.insert(it.value(),index.data().toString());
            }
        }
        logEvent("keyboard.device.command-identities",{{"available",available()},
            {"commands",ids.size()},{"status",problem},{"source_writes",false}});
        if(changed)changed();
    }
};
}
