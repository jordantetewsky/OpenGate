// SPDX-License-Identifier: MIT
#pragma once
#include <QMap>
#include "nativearrangement.h"
#include "nativeworkspacelayoutplan.h"

namespace Unbound {
// One lease per independent native position, plus the optional page-wide lease.
class NativeWorkspaceLayouts {
public:
    NativeArrangement *get(const QString &anchor) const { return regions.value(anchor); }
    NativeArrangement *root() const { return get({}); }
    void insert(const QString &anchor,NativeArrangement *layout) { regions.insert(anchor,layout); }
    bool active() const {
        for (auto layout:regions) if (layout->active()) return true;
        return false;
    }
    bool scoped() const {
        for (auto layout:regions) if (layout->scoped()) return true;
        return false;
    }
    NativeArrangement *holding(const QString &panel) const {
        for (auto layout:regions) if (layout->contains(panel)) return layout;
        return nullptr;
    }
    NativeArrangement *at(QWidget *target) const {
        if (!target) return nullptr;
        for (auto layout:regions)
            if (layout->scoped() && layout->surface() && layout->surface()->isAncestorOf(target)) return layout;
        auto outer=root();
        return outer && outer->active() && outer->surface()->isAncestorOf(target) ? outer : nullptr;
    }
    bool overlapsPosition(QWidget *pane) const {
        if (!pane) return false;
        for (auto layout:regions) if (auto marker=layout->positionSurface())
            if (pane==marker || pane->isAncestorOf(marker) || marker->isAncestorOf(pane)) return true;
        return false;
    }
    NativeArrangement *withTarget(const QString &key) const {
        if (key==nativeRemainderId()) return root();
        if (auto layout=holding(key)) return layout;
        for (auto layout:regions) if (layout->hasTarget(key)) return layout;
        return nullptr;
    }
    QList<QJsonObject> saved() const {
        QList<QJsonObject> result;
        for (auto layout:regions) if (layout->active()) result.append(layout->savedPlan("edit"));
        return result;
    }
    bool restore(bool dockPanels) {
        // The page lease can contain scoped markers inside its native remainder.
        // Return the original page layout before releasing those positions.
        for (auto layout:regions) if (!layout->restore(dockPanels)) return false;
        return true;
    }
    void abandonForQuit() {
        for (auto layout:regions) layout->abandonForQuit();
    }
    void dispose() {
        for (auto layout:regions) {
            layout->restored={};layout->resized={};layout->prepareRestore={};
        }
        restore(false);
        qDeleteAll(regions);
        regions.clear();
    }
private:
    QMap<QString,NativeArrangement *> regions;
};
}
