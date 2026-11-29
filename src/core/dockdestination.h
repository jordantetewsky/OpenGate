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
// Window order matters only when multiple eligible windows cover the pointer.
// Keep the provider live for overlaps; never retain a stale stack during a drag.
inline DockDestination resolveDockDestination(QWidget *source, QPoint pointer, const QList<QWidget *> &overlays,
    const std::function<QList<qint64>()> &orderedWindows = nativeOrderedWindowNumbers)
{
    QWidget *destination = nullptr;
    QHash<qint64, QWidget *> windows;
    QList<QWidget *> underPointer; bool possible = false;
    for (auto candidate : QApplication::topLevelWidgets()) {
        if (candidate == source || overlays.contains(candidate) || !candidate->isVisible() || candidate->isMinimized()) continue;
        if (!candidate->frameGeometry().contains(pointer)) continue;
        underPointer.append(candidate); possible |= candidate->objectName().startsWith("unboundFloating_") || hasNativeDockTargets(candidate);
    }
    // Free dragging needs no WindowServer query. When a target is possible we
    // still use the current native stack, including non-dockable occluders.
    if (!possible) return {};
    if (underPointer.size()==1) destination=underPointer.first();
    else {
        for (auto candidate : underPointer) windows.insert(nativeWindowNumber(candidate),candidate);
        for (auto number : orderedWindows()) {
            auto hit = windows.value(number);
            if (!hit || !hit->frameGeometry().contains(pointer)) continue;
            if (hit->objectName().startsWith("unboundFloating_") || hasNativeDockTargets(hit)) destination = hit;
            break;
        }
    }
    if (!destination) return {};
    if(!destination->objectName().startsWith("unboundFloating_")) {
        const auto hit=selectNativeDockScope(destination,pointer);
        return {hit.surface,hit.frame,hit.drop};
    }
    const auto surfaces=dockSurfaces(destination);
    if(surfaces.isEmpty()) {
        const auto frame=destination->frameGeometry();
        return {destination,frame,selectPanelDrop(frame,pointer,DropPlacement::None,dockTitleBounds(destination))};
    }
    const auto hit=selectDockScope(surfaces,destination,pointer);
    return {hit.surface,hit.frame,hit.drop};
}
}
