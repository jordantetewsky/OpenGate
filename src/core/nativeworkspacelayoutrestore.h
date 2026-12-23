// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include "nativeworkspacelayouts.h"
#include "panelgroup.h"
#include "toolbars.h"

namespace Unbound {
// Validate and assemble a workspace checkpoint through the existing region and
// session owners. The binding retains responsibility for UI dispatch.
class NativeWorkspaceLayoutRestore {
public:
    using Sessions=QHash<QString,QPointer<ManagedPanelSession>>;
    struct Hooks {
        std::function<NativeArrangement *(const QString &)> ensure;
        std::function<QString(const QString &)> title;
        std::function<void(const QString &)> reveal;
        std::function<QString()> prepare;
        std::function<void()> beforeMount;
    };
    NativeWorkspaceLayoutRestore(NativeWorkspaceLayouts &layouts,const Sessions &registry)
        : layouts(layouts),registry(registry) {}
    bool waiting() const { return !pending.isEmpty(); }
    void cancel() { pending={}; }
    QJsonObject saved() const { return waiting() ? pending : NativeWorkspaceLayoutPlan::encode(layouts.saved()); }
    QString validate(const QJsonObject &saved,const QJsonArray &floatingGroups={}) const {
        QSet<QString> available;
        for (auto it=registry.begin();it!=registry.end();++it) if (it.value()) available.insert(it.key());
        const auto error=NativeWorkspaceLayoutPlan::validate(saved,available);
        if (!error.isEmpty()) return error;
        QSet<QString> docked;
        for (const auto &region:NativeWorkspaceLayoutPlan::layouts(saved))
            docked.unite(NativeWorkspaceLayoutPlan::members(region));
        for (const auto &group:floatingGroups) {
            QStringList members;groupTreeNames(PanelGroup::savedTree(group.toObject()),members);
            for (const auto &id:members) if (docked.contains(id))
                return QStringLiteral("A saved panel belongs to both native and floating groups.");
        }
        return {};
    }
    QString setPending(const QJsonObject &saved,const QJsonArray &floatingGroups={}) {
        const auto error=validate(saved,floatingGroups);
        if (error.isEmpty()) pending=saved; else logEvent("workspace.native-plan.failed",{{"error",error}});
        return error;
    }
    QStringList requiredPanels() const {
        QSet<QString> result;
        for (const auto &region:NativeWorkspaceLayoutPlan::layouts(pending))
            result.unite(NativeWorkspaceLayoutPlan::members(region));
        return result.values();
    }
    QString preparePending(QWidget *page,const Hooks &hooks) {
        if (pending.isEmpty()) return {};
        for (const auto &region:NativeWorkspaceLayoutPlan::layouts(pending)) {
            const auto anchor=region["anchor"].toString();
            if (anchor.isEmpty()) continue;
            auto layout=hooks.ensure(anchor);
            if (layout->active() || layout->positionPrepared()) continue;
            auto session=registry.value(anchor);
            if (!page || !page->isVisible() || !session || session->active())
                return QStringLiteral("A saved native anchor position is unavailable.");
            auto surface=panelSurface(page,anchor);
            if ((!surface || !surface->isVisible()) && hooks.reveal) {
                hooks.reveal(anchor);
                surface=panelSurface(page,anchor);
                if (!surface || !surface->isVisible()) return {};
            }
            if (!NativePanelPosition::supported(surface,page) || layouts.overlapsPosition(surface))
                return QStringLiteral("A saved native anchor position is unavailable.");
            if (hooks.prepare) {const auto error=hooks.prepare();if(!error.isEmpty())return error;}
            if (hooks.beforeMount) hooks.beforeMount();
            const auto error=layout->preparePosition(surface,page,session,anchor,hooks.title(anchor));
            if (!error.isEmpty()) return error;
        }
        return {};
    }
    bool positionsReady() const {
        for (const auto &region:NativeWorkspaceLayoutPlan::layouts(pending)) {
            const auto anchor=region["anchor"].toString();
            if (anchor.isEmpty()) continue;
            auto layout=layouts.get(anchor);
            if (!layout || !layout->positionPrepared()) return false;
        }
        return true;
    }
    QStringList pendingFloatingAnchors() const {
        QStringList result;
        for (const auto &region:NativeWorkspaceLayoutPlan::layouts(pending)) {
            const auto anchor=region["anchor"].toString();
            if (!anchor.isEmpty() && !region["panels"].toObject().contains(anchor)) result.append(anchor);
        }
        return result;
    }
    QString mount(QWidget *page,const Hooks &hooks) {
        if (pending.isEmpty() || !page || !page->isVisible()) return {};
        auto regions=NativeWorkspaceLayoutPlan::layouts(pending);
        if (layouts.active()) {
            const auto error=restorePresentation(pending);
            if (error.isEmpty()) pending={};
            return error;
        }
        for (const auto &region:regions) {
            const auto anchor=region["anchor"].toString();
            if (!anchor.isEmpty() && (!layouts.get(anchor) || !layouts.get(anchor)->positionPrepared())) return {};
            for (const auto &id:region["panels"].toObject().keys()) {
                auto session=registry.value(id);
                if (!session || !session->active() || session->grouped()) return {};
            }
        }
        // A page-wide layout moves the native remainder, so mount its scoped
        // positions first and preserve them when the remainder is transferred.
        std::stable_sort(regions.begin(),regions.end(),[](const QJsonObject &a,const QJsonObject &b) {
            return !a["anchor"].toString().isEmpty() && b["anchor"].toString().isEmpty();
        });
        {
            for (const auto &region:regions) {
                if (hooks.prepare) {const auto error=hooks.prepare();if(!error.isEmpty())return error;}
                if (hooks.beforeMount) hooks.beforeMount();
                QHash<QString,ManagedPanelSession *> members;
                for (const auto &id:region["panels"].toObject().keys()) members[id]=registry.value(id);
                const auto error=hooks.ensure(region["anchor"].toString())->initializeSaved(page,members,region,"edit");
                if (!error.isEmpty()) {
                    const bool recovered=layouts.restore(true);
                    return recovered ? error : error+QStringLiteral(" Native recovery is incomplete.");
                }
            }
            pending={};
        }
        return {};
    }
    QString restorePresentation(const QJsonObject &saved,bool *presentationChanged=nullptr) {
        if(presentationChanged)*presentationChanged=false;
        const auto regions=NativeWorkspaceLayoutPlan::layouts(saved);
        if (regions.size()!=layouts.saved().size()) return QStringLiteral("The native regions changed.");
        bool changed=false;
        {
            QList<QPair<NativeArrangement *,QJsonObject>> previous;
            for (const auto &region:regions) {
                auto layout=layouts.get(region["anchor"].toString());
                if (!layout || !layout->active()) return QStringLiteral("A native region is unavailable.");
                const auto current=layout->savedPlan("edit");
                changed |= current!=region;
                previous.append({layout,current});
            }
            for (int i=0;i<regions.size();++i) {
                const auto error=previous[i].first->restorePresentation(regions[i]);
                if (error.isEmpty()) continue;
                for (int rollback=i;rollback>=0;--rollback)
                    if (!previous[rollback].first->restorePresentation(previous[rollback].second).isEmpty())
                        return error+QStringLiteral(" Native presentation recovery is incomplete.");
                return error;
            }
        }
        if(presentationChanged)*presentationChanged=changed;
        return {};
    }
private:
    NativeWorkspaceLayouts &layouts;
    const Sessions &registry;
    QJsonObject pending;
};
}
