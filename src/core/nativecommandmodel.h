// SPDX-License-Identifier: MIT
#pragma once
#include <QAbstractProxyModel>
#include <QSet>
#include <QTreeView>

namespace Unbound {
// Borrows the command source identified by the native editor's commands widget.
// Multiple distinct sources or cyclic proxy chains are not a usable catalog.
inline QAbstractItemModel *nativeCommandModel(QWidget *editor) {
    QAbstractItemModel *source=nullptr;
    if(editor)for(auto view:editor->findChildren<QTreeView *>()) {
        auto model=view->model();
        if(!model || model->columnCount()<2)continue;
        bool commandsWidget=false;
        for(auto parent=view->parentWidget();parent && parent!=editor;parent=parent->parentWidget())
            if(QByteArray(parent->metaObject()->className())=="UiActionsEditorCommandsWidgetImp")commandsWidget=true;
        if(!commandsWidget)continue;
        QSet<QAbstractItemModel *> seen;
        while(auto proxy=qobject_cast<QAbstractProxyModel *>(model)) {
            if(seen.contains(model) || seen.size()>=64 || !proxy->sourceModel())return nullptr;
            seen.insert(model);model=proxy->sourceModel();
        }
        if(source && source!=model)return nullptr;
        source=model;
    }
    return source;
}
}
