// SPDX-License-Identifier: MIT
#pragma once
#include <QRect>
#include <array>

namespace Unbound {
enum class DropPlacement { None, Left, Right, Above, Below, Tab };
struct DropSelection {
    DropPlacement placement = DropPlacement::None;
    QRect region, preview;
};

// Geometry only. The caller resolves a visible destination before invoking this.
inline DropSelection selectPanelDrop(const QRect &surface, QPoint pointer,
    DropPlacement previous = DropPlacement::None, const QRect &title = {})
{
    if (surface.width() < 8 || surface.height() < 8 || !surface.contains(pointer)) return {};
    const int x = qMin(24, qMax(1, surface.width() / 5));
    const int y = qMin(24, qMax(1, surface.height() / 5));
    const auto header = title.intersected(surface);
    // Reserve the outer edge for splitting without consuming the middle of a
    // short title strip. Tab and split acquisition regions never overlap.
    const int top = !header.isEmpty() && header.top()==surface.top()
        ? qMin(12,qMax(1,header.height()/3)) : y;
    const QRect center = surface.adjusted(x, top, -x, -y);
    // Actual title chrome and the middle third offer tabbing. Neutral approach
    // space separates the central target from every edge split target.
    const QRect tab = header.intersected(center);
    const QRect centerTab = center.adjusted(center.width()/3,center.height()/3,
        -center.width()/3,-center.height()/3);
    if (tab.contains(pointer)) return {DropPlacement::Tab, tab, surface};
    if (centerTab.contains(pointer)) return {DropPlacement::Tab, centerTab, surface};
    const std::array<DropSelection, 6> regions{{
        {DropPlacement::Left, QRect(surface.left(), surface.top(), x, surface.height()),
            QRect(surface.left(), surface.top(), surface.width()/2, surface.height())},
        {DropPlacement::Right, QRect(surface.right()-x+1, surface.top(), x, surface.height()),
            QRect(surface.left()+surface.width()/2, surface.top(), surface.width()-surface.width()/2, surface.height())},
        {DropPlacement::Above, QRect(center.left(), surface.top(), center.width(), top),
            QRect(surface.left(), surface.top(), surface.width(), surface.height()/2)},
        {DropPlacement::Below, QRect(center.left(), surface.bottom()-y+1, center.width(), y),
            QRect(surface.left(), surface.top()+surface.height()/2, surface.width(), surface.height()-surface.height()/2)},
        {DropPlacement::Tab, tab, surface},
        {DropPlacement::Tab, centerTab, surface}
    }};
    // Retention is clipped to the destination: leaving it always means free floating.
    for (const auto &region : regions)
        if (!region.region.isEmpty() && region.placement == previous && region.region.adjusted(-4,-4,4,4).contains(pointer)) return region;
    for (const auto &region : regions) if (region.region.contains(pointer)) return region;
    return {};
}
}
