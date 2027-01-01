// SPDX-License-Identifier: MIT
#pragma once
#include <QApplication>
#include <QHash>
#include "../platform/workspacewindowintegration.h"
#include "docksurfaces.h"
#include "nativedocksurfaces.h"
#include "dockscopetargets.h"
namespace Unbound {
struct DockDestination { QWidget *surface = nullptr; QRect frame; DropSelection drop; };
inline DockDestination windowDockDestination(QWidget *window, QPoint pointer,
    QWidget *previousSurface, DropPlacement previousPlacement,DockGeometry *geometry=nullptr)
{
    DockScopeHit hit;
    if (!window->objectName().startsWith("unboundFloating_")) hit=selectNativeDockScope(window,pointer,geometry);
    else {
        const auto surfaces=dockSurfaces(window);
        hit=surfaces.isEmpty()?DockScopeHit{window,window->frameGeometry(),{}}:selectDockScope(surfaces,window,pointer,false,geometry);
    }
    if (!hit.surface) return {};
    if (hit.drop.placement==DropPlacement::None)
        hit.drop=selectPanelDrop(hit.frame,pointer,hit.surface==previousSurface?previousPlacement:DropPlacement::None,
            geometry?geometry->title(hit.surface):dockTitleBounds(hit.surface));
    return hit.drop.placement==DropPlacement::None?DockDestination{}:DockDestination{hit.surface,hit.frame,hit.drop};
}
// Window order matters only when multiple eligible windows cover the pointer.
// Keep the provider live for overlaps; never retain a stale stack during a drag.
inline DockDestination resolveDockDestination(QWidget *source, QPoint pointer, const QList<QWidget *> &overlays,
    const std::function<QList<qint64>()> &orderedWindows = nativeDockWindowOrder,
    QWidget *previousSurface = nullptr, DropPlacement previousPlacement = DropPlacement::None,
    DockGeometry *geometry=nullptr)
{
    QWidget *destination = nullptr;
    QHash<qint64, QWidget *> windows;
    QHash<QWidget *, DockDestination> hits;
    QList<QWidget *> underPointer; bool possible = false;
    for (auto candidate : QApplication::topLevelWidgets()) {
        if (candidate == source || overlays.contains(candidate) || !candidate->isVisible() || candidate->isMinimized()) continue;
        if (!candidate->frameGeometry().contains(pointer)) continue;
        underPointer.append(candidate);
        const auto hit=windowDockDestination(candidate,pointer,previousSurface,previousPlacement,geometry);
        if (hit.surface) { hits.insert(candidate,hit); possible=true; }
    }
    // Neutral panel content needs no WindowServer query. When a target is possible we
    // still use the current native stack, including non-dockable occluders.
    if (!possible) return {};
    if (underPointer.size()==1) destination=underPointer.first();
    else {
        for (auto candidate : underPointer) windows.insert(nativeWindowNumber(candidate),candidate);
        for (auto number : orderedWindows()) {
            auto hit = windows.value(number);
            if (!hit || !hit->frameGeometry().contains(pointer)) continue;
            destination = hit;
            break;
        }
    }
    return hits.value(destination);
}
}
