// SPDX-License-Identifier: MIT
#pragma once
#include "nativeworkspacelayoutrestore.h"
#include "panelgroup.h"
#include "toolbars.h"
#include "workspaceviewport.h"
namespace Unbound {
// Bind session commands and saved workspace state to the page coordinator. UI
// controls and native menus call this same route; it owns no window chrome.
class NativeWorkspaceBinding : public QObject {
public:
    explicit NativeWorkspaceBinding(QObject *owner) : QObject(owner) {}
    ~NativeWorkspaceBinding() override {
        if (nativeTargetPage) unregisterNativeDockSurfaces(nativeTargetPage);
        busy=true;layouts.dispose();
    }
    void abandonForQuit() {
        busy=true; restorePlan.cancel(); changed={}; resized={}; beforeMount={}; prepareMount={}; failed={}; sectionDetached={};
        if(nativeTargetPage)unregisterNativeDockSurfaces(nativeTargetPage);
        nativeTargetPage=nullptr; nativeTargets.clear();
        layouts.abandonForQuit(); registry.clear();
    }
    std::function<void()> changed;
    std::function<void()> resized;
    std::function<void()> beforeMount;
    std::function<void(const QString &)> revealAnchor;
    std::function<QString()> prepareMount;
    std::function<void(const QString &)> failed;
    std::function<void(PanelGroup *)> sectionDetached;
    QString detachSection(const QJsonObject &tree,QRect frame,QPoint pointer) {
        QStringList names;
        if (busy || !active() || !groupTreeNames(tree,names) || names.size()<2 || names.contains(nativeRemainderId()))
            return QStringLiteral("Choose a retained panel section to detach.");
        auto region=layouts.holding(names.first());
        if (!region) return QStringLiteral("The native section is unavailable.");
        auto &arrangement=*region;
        UiWorkTiming timing("workspace.native-section.transfer",arrangement.surface()->window());
        QList<ManagedPanelSession *> members;
        for (const auto &id : names) {
            auto session=registry.value(id);
            if (!session || layouts.holding(id)!=region) return QStringLiteral("The native section changed before detachment.");
            members.append(session);
        }
        QScopedValueRollback<bool> guard(busy,true);
        const auto previous=arrangement.savedPlan("edit");
        QPointer<QWidget> page=members.first()->pageWidget();
        const auto rollback=[&](const QString &error) {
            if (!arrangement.restore(false)) return error+QStringLiteral(" Native restoration requires recovery.");
            const auto anchor=previous.value("anchor").toString();
            if (!anchor.isEmpty()) {
                auto session=registry.value(anchor);
                if (!session || session->grouped()) return error+QStringLiteral(" The native anchor is unavailable for recovery.");
                if (session->active()) {
                    const auto dockError=session->dock();
                    if (!dockError.isEmpty()) return error+QStringLiteral(" ")+dockError;
                }
                const auto prepareError=arrangement.preparePosition(panelSurface(page,anchor),page,session,anchor,anchor);
                if (!prepareError.isEmpty()) return error+QStringLiteral(" ")+prepareError;
            }
            QHash<QString,ManagedPanelSession *> original;
            for (const auto &id : previous["panels"].toObject().keys()) if (registry.value(id)) original[id]=registry.value(id);
            const auto restored=arrangement.initializeSaved(page,original,previous,"edit");
            logEvent("workspace.native-section.rollback",{{"error",error},{"rollback_error",restored}});
            return restored.isEmpty() ? error : error+QStringLiteral(" ")+restored;
        };
        for (const auto &id : names) if (!arrangement.detach(id,true)) return rollback(QStringLiteral("Could not release the native section."));
        auto group=new PanelGroup(parent());
        const auto error=group->initialize(members,tree,frame);
        if (!error.isEmpty()) { group->dissolve(false,true); delete group; return rollback(error); }
        if (sectionDetached) sectionDetached(group);
        auto floating=static_cast<WorkspaceFloatingHost *>(group->window());
        floating->move(pointer-QPoint(80,12)); floating->raise(); floating->activateWindow();
        floating->beginPointerDrag(pointer,true);
        logEvent("workspace.native-section.detach",{{"panels",QJsonArray::fromStringList(names)},{"x",pointer.x()},{"y",pointer.y()}});
        if (changed) changed();
        return {};
    }
    void registerPanel(const QString &id,ManagedPanelSession *session,const QString &title={}) {
        registry[id]=session; titles[id]=title.isEmpty() ? id : title;
    }
    void refreshNativeTargets(QWidget *page) {
        if (busy) {
            if (!refreshQueued) {
                refreshQueued=true; QPointer<QWidget> retained=page;
                QTimer::singleShot(0,this,[this,retained] { refreshQueued=false;refreshNativeTargets(retained); });
            }
            return;
        }
        if (nativeTargetPage) unregisterNativeDockSurfaces(nativeTargetPage);
        nativeTargets.clear(); nativeTargetPage=page;
        auto outer=layouts.root();
        if (!page || !page->isVisible() || (outer && outer->active() && !outer->nativeRemainder())) return;
        QList<QWidget *> surfaces;
        for (auto it=registry.begin();it!=registry.end();++it) if (it.value() && !it.value()->active()) {
            if (it.key()=="frameEditToolbarTop" || it.key()=="unboundWorkspaceToolbar") continue;
            auto surface=panelSurface(page,it.key());
            if (NativePanelPosition::supported(surface,page) &&
                !layouts.overlapsPosition(surface) && (!outer || !outer->active() || outer->nativeRemainder()->isAncestorOf(surface))) {
                nativeTargets[it.key()]=surface;
                surfaces.append(surface);
            }
        }
        QPointer<QWidget> retained=page;
        registerNativeDockSurfaces(page->window(),page,surfaces,[retained] {
            return nativeWorkspaceDockBounds(retained);
        });
    }
    QString targetName(QWidget *target) const {
        if (target && target==nativeTargetPage) return nativeRemainderId();
        for (auto it=nativeTargets.begin();it!=nativeTargets.end();++it) if (it.value()==target) return it.key();
        return dockTargetKey(target);
    }
    bool contains(const QString &id) const { return layouts.holding(id); }
    bool selected(const QString &id) const {
        auto layout=layouts.holding(id);
        return layout && layout->selected(id);
    }
    bool active() const { return layouts.active(); }
    bool scoped() const { return layouts.scoped(); }
    bool retainsNativePositions() const { return scoped() || (layouts.root() && layouts.root()->nativeRemainder()); }
    bool ownsTarget(QWidget *target) const {
        auto outer=layouts.root();
        if (target && target==nativeTargetPage && target->isVisible() &&
            (!outer || !outer->active() || outer->nativeRemainder()) && !nativeWorkspaceDockBounds(target).isEmpty()) return true;
        for (auto pane:nativeTargets) if (pane && pane==target && pane->isVisible()) return true;
        return layouts.at(target) && !dockTargetKey(target).isEmpty();
    }
    QString validate(const QJsonObject &saved,const QJsonArray &floatingGroups={}) const {
        return restorePlan.validate(saved,floatingGroups);
    }
    QString setPending(const QJsonObject &saved,const QJsonArray &floatingGroups={}) {
        return restorePlan.setPending(saved,floatingGroups);
    }
    QStringList requiredPanels() const { return restorePlan.requiredPanels(); }
    QStringList pendingFloatingAnchors() const { return restorePlan.pendingFloatingAnchors(); }
    bool pendingPositionsReady() const { return restorePlan.positionsReady(); }
    QString preparePending(QWidget *page) {
        if (busy) return {};
        QScopedValueRollback<bool> guard(busy,true);
        return restorePlan.preparePending(page,restoreHooks());
    }
    void queueRestore(QWidget *page) {
        if (queued || !restorePlan.waiting() || busy) return;
        queued=true; QPointer<QWidget> safePage=page;
        QTimer::singleShot(0,this,[this,safePage] {
            queued=false; const auto error=restoreReady(safePage);
            if (!error.isEmpty() && failed) failed(error);
        });
    }
    QString restoreReady(QWidget *page) {
        if (busy || !restorePlan.waiting()) return {};
        QString error;
        {
            QScopedValueRollback<bool> guard(busy,true);
            error=restorePlan.mount(page,restoreHooks());
        }
        if (error.isEmpty() && !restorePlan.waiting() && changed) changed();
        return error;
    }
    QJsonObject saved() const { return restorePlan.saved(); }
    QString defaultDockTarget() const {
        if (!active() || scoped()) return nativeRemainderId();
        if (auto window=layouts.root()) {
            if (window->nativeRemainder()) return nativeRemainderId();
            QStringList names;groupTreeNames(window->snapshot(),names);
            if (names.contains("frameConformTimelines")) return QStringLiteral("frameConformTimelines");
            return names.value(0,nativeRemainderId());
        }
        return nativeRemainderId();
    }
    QString parkedPanelTarget() const {
        if (auto layout=layouts.root()) {
            const auto panels=layout->savedPlan("edit")["panels"].toObject();
            if (panels.contains("widgetEditInspector")) return QStringLiteral("widgetEditInspector");
            return panels.keys().value(0);
        }
        return {};
    }
    QString restorePresentation(const QJsonObject &saved) {
        if (busy) return QStringLiteral("The native workspace is changing.");
        QString error;bool presentationChanged=false;
        {
            QScopedValueRollback<bool> guard(busy,true);
            error=restorePlan.restorePresentation(saved,&presentationChanged);
        }
        // The planner still reconciles panel headers and visibility after an
        // expansion transfer. Only a changed checkpoint needs a full caller,
        // native toggle and docking-target refresh.
        if (error.isEmpty() && presentationChanged && changed) changed();
        return error;
    }
    QString dock(QWidget *page,const QHash<QString,ManagedPanelSession *> &sessions,const QJsonObject &tree,
        const QString &target,Qt::Orientation direction,bool before,NativeArrangement *destination=nullptr) {
        if (busy) return QStringLiteral("The native workspace is changing.");
        auto layout=destination ? destination : layouts.withTarget(target);
        if (!layout && target!=nativeRemainderId()) return QStringLiteral("The native drop target is unavailable.");
        if (!layout) layout=ensureLayout({});
        QString error;
        {
            QScopedValueRollback<bool> guard(busy,true);
            if (!layout->active()) {
                if (prepareMount) {const auto failure=prepareMount();if(!failure.isEmpty())return failure;}
                if (beforeMount) beforeMount();
                error=layout->initialize(page,sessions,splitGroupTree({{"panel",nativeRemainderId()}},tree,direction,before));
            } else {
                const auto key=target==nativeRemainderId() && direction!=Qt::Orientation(0) ?
                    layout->outerTarget() : target;
                error=layout->add(sessions,tree,key,direction,before);
            }
            if (error.isEmpty()) restorePlan.cancel();
        }
        if (error.isEmpty() && changed) changed();
        return error;
    }
    QString dockSelection(QWidget *page,const QString &id,PanelGroup *group,const QString &target,
        Qt::Orientation direction,bool before,QWidget *targetWidget=nullptr) {
        if (busy || !page || !page->isVisible()) return QStringLiteral("Open the native page before docking here.");
        auto selected=registry.value(id);
        if (!selected || !selected->active() || contains(id)) return QStringLiteral("Choose a floating panel or group.");
        QHash<QString,ManagedPanelSession *> panels;
        const auto previous=group ? group->snapshot() : QJsonObject();
        const auto tree=group ? PanelGroup::savedTree(previous) : QJsonObject{{"panel",id}};
        for (auto it=registry.begin();it!=registry.end();++it)
            if (it.value() && (group ? group->contains(it.value()) : it.key()==id)) panels[it.key()]=it.value();
        const auto sourcePanels=panels;
        const bool initial=target!=nativeRemainderId() && nativeTargets.value(target);
        if (initial) {
            QScopedValueRollback<bool> guard(busy,true);
            auto &arrangement=*ensureLayout(target);
            auto anchor=registry.value(target);
            if (!anchor || anchor->active()) return QStringLiteral("The native drop target changed.");
            if (!NativePanelPosition::supported(nativeTargets.value(target),page)) return QStringLiteral("The native drop position changed.");
            logEvent("workspace.native-position.drop.request",{{"source",id},{"anchor",target},{"members",panels.size()},
                {"orientation",int(direction)},{"before",before}});
            if(prepareMount){const auto error=prepareMount();if(!error.isEmpty())return error;}
            if (beforeMount) beforeMount();
            auto error=arrangement.preparePosition(nativeTargets.value(target),page,anchor,target,titles.value(target,target));
            if (!error.isEmpty()) return error;
            if (group) group->dissolve(false,true);
            panels[target]=anchor;
            auto scopedTree=splitGroupTree({{"panel",target}},tree,direction,before);
            if (direction==Qt::Orientation(0)) scopedTree["selected"]=before ? 0 : 1;
            error=arrangement.initialize(page,panels,scopedTree);
            if (!error.isEmpty()) {
                const bool released=arrangement.restore(false);
                if (released && anchor->active()) {
                    const auto dockError=anchor->dock();
                    if (!dockError.isEmpty()) error+=QStringLiteral(" ")+dockError;
                }
                if (group) {
                    QList<ManagedPanelSession *> members; for (auto session : sourcePanels) members.append(session);
                    const auto rollback=group->initialize(members,tree,WorkspaceSettings::rectangle(previous));
                    if (rollback.isEmpty()) group->restore(previous);
                    else error+=QStringLiteral(" ")+rollback;
                }
                if (!released) error+=QStringLiteral(" Native position recovery is incomplete.");
            } else { restorePlan.cancel(); if (changed) changed(); }
            logEvent("workspace.native-position.drop",{{"source",id},{"anchor",target},{"success",error.isEmpty()},{"error",error}});
            return error;
        }
        logEvent("workspace.native-transfer.request",{{"panel",id},{"members",panels.size()},{"target",target},{"orientation",int(direction)}});
        if (group) group->dissolve(false,true);
        const auto error=dock(page,panels,tree,target,direction,before,
            target==nativeRemainderId() ? layouts.root() : layouts.at(targetWidget));
        if (!error.isEmpty() && group) {
            QList<ManagedPanelSession *> members; for (auto session : panels) members.append(session);
            const auto rollback=group->initialize(members,tree,WorkspaceSettings::rectangle(previous));
            if (rollback.isEmpty()) group->restore(previous);
            else return error+QStringLiteral(" Original group could not be rebuilt: ")+rollback;
        }
        return error;
    }
    bool applyingVisibility() const {return visibilityChange;}
    bool setVisible(const QString &id,bool visible) {
        auto region=layouts.holding(id);
        if (busy || !region) return false; QScopedValueRollback<bool> guard(busy,true);
        bool result=false;
        {
            QScopedValueRollback<bool> applying(visibilityChange,true);
            result=region->setPanelVisible(id,visible);
        }
        if (result && changed) changed();
        return result;
    }
    bool detach(const QString &id) {
        auto region=layouts.holding(id);
        if (busy || !region) return false;
        bool result=false;
        {
            QScopedValueRollback<bool> guard(busy,true);
            result=region->detach(id);
            if (result) if (auto session=registry.value(id)) if (session->floating()) session->setHiddenByUser(false);
        }
        if (result && changed) changed();
        return result;
    }
    bool release(bool dockPanels = false) {
        if (busy) return false; QScopedValueRollback<bool> guard(busy,true);
        restorePlan.cancel(); const bool result=layouts.restore(dockPanels);
        if (!result) logEvent("workspace.native-recovery.failed");
        if (result && changed) changed(); return result;
    }
private:
    NativeArrangement *ensureLayout(const QString &anchor) {
        if (auto existing=layouts.get(anchor)) return existing;
        auto layout=new NativeArrangement(this);
        layouts.insert(anchor,layout);
        layout->restored=[this] { if (changed) changed(); };
        layout->resized=[this] { if (resized) resized(); };
        layout->prepareRestore=[this] { return prepareMount?prepareMount():QString(); };
        layout->detachRequested=[this](const QString &id) { detach(id); };
        layout->tearOff=[this,layout](const QString &id,QRect frame,QPoint pointer) {
            if (busy) return;
            QPointer<ManagedPanelSession> session=registry.value(id);
            if (!session || session->hiddenByUser()) return;
            {
                QScopedValueRollback<bool> guard(busy,true);
                if (!layout->detach(id,true) || !session || !session->floating()) return;
            }
            QPointer<WorkspaceFloatingHost> floating=static_cast<WorkspaceFloatingHost *>(session->window());
            if (changed) changed();
            if (floating) floating->beginTearOff(frame,pointer);
        };
        layout->tearOffSection=[this](const QJsonObject &tree,QRect frame,QPoint pointer) {
            const auto error=detachSection(tree,frame,pointer);
            if (!error.isEmpty() && failed) failed(error);
        };
        return layout;
    }
    NativeWorkspaceLayouts layouts;
    QHash<QString,QPointer<ManagedPanelSession>> registry;
    QHash<QString,QString> titles;
    QHash<QString,QPointer<QWidget>> nativeTargets;
    QPointer<QWidget> nativeTargetPage;
    NativeWorkspaceLayoutRestore restorePlan{layouts,registry};
    NativeWorkspaceLayoutRestore::Hooks restoreHooks() {
        return {[this](const QString &anchor) { return ensureLayout(anchor); },
            [this](const QString &id) { return titles.value(id,id); },revealAnchor,prepareMount,beforeMount};
    }
    bool busy=false,queued=false,refreshQueued=false,visibilityChange=false;
};
}
