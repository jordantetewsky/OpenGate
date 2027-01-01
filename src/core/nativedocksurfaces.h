// SPDX-License-Identifier: MIT
#pragma once
#include <QPointer>
#include <QWidget>
#include <functional>
#include "dockscopetargets.h"
namespace Unbound {
struct NativeDockScope {
    QPointer<QWidget> window,owner;
    QList<QPointer<QWidget>> cells;
    std::function<QRect()> contentBounds;
};
inline QList<NativeDockScope> &nativeDockScopes() { static QList<NativeDockScope> scopes; return scopes; }
inline void unregisterNativeDockSurfaces(QWidget *owner) {
    auto &scopes=nativeDockScopes();
    for (int i=scopes.size()-1;i>=0;--i)
        if (!scopes[i].owner || !scopes[i].window || scopes[i].owner==owner) scopes.removeAt(i);
}
// A native page can additionally expose its content edges through the same
// registry. Screen edges and reserved header/footer bands are never targets.
inline bool registerNativeDockSurfaces(QWidget *window,QWidget *owner,const QList<QWidget *> &cells,
                                      std::function<QRect()> contentBounds={}) {
    if (!window || !owner || owner==window || owner->isWindow() || owner->window()!=window || cells.size()>32) return false;
    NativeDockScope scope; scope.window=window; scope.owner=owner; scope.contentBounds=std::move(contentBounds);
    for (auto cell : cells) {
        if (!cell || cell==owner || !owner->isAncestorOf(cell) || scope.cells.contains(cell)) return false;
        scope.cells.append(cell);
    }
    unregisterNativeDockSurfaces(owner);
    if (nativeDockScopes().size()>=32) return false;
    nativeDockScopes().append(scope); return true;
}
inline bool hasNativeDockTargets(QWidget *window) {
    for (const auto &scope:nativeDockScopes()) if(scope.window==window && scope.owner && scope.owner->isVisible()) {
        if(scope.contentBounds && !scope.contentBounds().isEmpty())return true;
        for(auto cell:scope.cells)if(cell && cell->isVisible() && scope.owner->isAncestorOf(cell))return true;
    }
    return false;
}
inline DockScopeHit nativeWorkspaceDockTarget(QWidget *window,QPoint pointer) {
    for(const auto &scope:nativeDockScopes()) {
        if(scope.window!=window || !scope.owner || !scope.owner->isVisible() || !scope.contentBounds)continue;
        const auto frame=scope.contentBounds();
        const auto drop=selectPanelDrop(frame,pointer);
        if(drop.placement==DropPlacement::None || drop.placement==DropPlacement::Tab)continue;
        return {scope.owner,frame,drop};
    }
    return {};
}
inline QList<QWidget *> nativeDockSurfaces(QWidget *window,const QPoint *pointer=nullptr) {
    QList<QWidget *> result;
    for (const auto &scope : nativeDockScopes()) if (scope.window==window && scope.owner && scope.owner->isVisible()) {
        if(pointer && scope.contentBounds && !scope.contentBounds().contains(*pointer))continue;
        for (auto cell : scope.cells) if (cell && cell->isVisible() && scope.owner->isAncestorOf(cell) && cell->width()>0 && cell->height()>0)
            result.append(cell);
    }
    return result;
}
inline DockScopeHit selectNativeDockScope(QWidget *window,QPoint pointer,DockGeometry *geometry=nullptr) {
    const auto workspace=nativeWorkspaceDockTarget(window,pointer);
    return workspace.surface?workspace:selectDockScope(nativeDockSurfaces(window,&pointer),window,pointer,true,geometry);
}
}
