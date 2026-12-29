// SPDX-License-Identifier: MIT
#pragma once
#include "colormanagerpanel.h"
#include "inputcustomizationpanel.h"
#include "nativepanelvisibility.h"
#include "nativerootlayout.h"
#include "panelsession.h"
#include "pagecontext.h"
#include "pinnedworkspaceheader.h"
#include "surfacereadiness.h"
#include "toolbars.h"
#include "viewerpreparation.h"
#include "workspacesettings.h"
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
#include "trackpadgesturemonitorpanel.h"
#endif

namespace Unbound {
// One request per panel. The inventory is built once before any drag, restore
// or shortcut can start a request. Resolve the current surface again on wake.
class PanelUndock {
public:
    struct Target {
        Target(QString label,QString name,QString toggle,bool contents)
            :label(std::move(label)),name(std::move(name)),toggle(std::move(toggle)),contents(contents) {}
        QString label,name,toggle;
        bool contents=false,desired=false,layoutIndependent=false;
        ManagedPanelSession *session=nullptr;
        QJsonObject saved;
        bool nativeUtility() const {
            return name==ColorManagerPanel::id() || name=="openGateGestureMonitor";
        }
        bool pending() const {return waiting;}
        void cancel() {++version;waiting=false;}
    private:
        friend class PanelUndock;
        unsigned version=0;
        bool waiting=false;
    };
    struct Hooks {
        QObject *owner;
        std::function<Target &(int)> target;
        std::function<QWidget *()> page;
        std::function<bool()> movable,stopping;
        std::function<bool(const QString &)> required;
        std::function<PinnedWorkspaceHeader *()> header;
        std::function<void(QWidget *)> prepareSizing;
        std::function<void(int)> update;
        std::function<void(int,const QString &)> failed;
        std::function<void(int,const QString &)> timedOut;
        std::function<QWidget *(QWidget *)> ownerFor;
        std::function<bool()> restoringWorkspace;
        std::function<void(QWidget *)> reserve;
        std::function<bool(const QString &)> dragging;
        std::function<void(int,QWidget *,const QString &)> complete;
    };
    PanelUndock(Hooks hooks,InputCustomizationPanel &input,ColorManagerPanel &colors
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
                ,TrackpadGestureMonitorPanel &monitor
#endif
                ):hooks(std::move(hooks)),input(input),colors(colors)
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
                ,monitor(monitor)
#endif
    {}
    void request(int index,bool restoring) {
        auto &panel=hooks.target(index);
        if(!restoring && !hooks.movable() && !panel.layoutIndependent && !panel.nativeUtility())return;
        if(panel.name=="frameEditToolbarTop") {
            panel.desired=false;
            return;
        }
        if(auto *header=hooks.header(); header && panel.name=="unboundWorkspaceToolbar" &&
           !(restoring && hooks.required(panel.name))) {
            if(!restoring)header->setShown(true);
            header->schedule();
            return;
        }
        if(hooks.stopping() || QApplication::activeModalWidget())return;
        if(panel.name=="unboundWorkspaceToolbar" && !panel.saved.contains("toolbar_float_pinned"))
            panel.saved["toolbar_float_pinned"]=true;
        if(panel.pending() || panel.session->active())return;
        auto *root=hooks.page();
        if(panel.name==InputCustomizationPanel::id()) {
            QString error;
            if(!input.ensure(root,error)) {
                hooks.failed(index,error);
                return;
            }
        }
        if(!restoring)panel.saved["hidden"]=false;
        if(panel.name==ColorManagerPanel::id())colors.ensure(root);
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
        if(panel.name==TrackpadGestureMonitorPanel::id())monitor.ensure(root);
#endif
        auto *surface=panelSurface(root,panel.name);
        if(surface && NativeRootLayout::ownsParkedWidget(surface,root)) {
            setNativePanelVisibility(resolveMainWindow(),panel.toggle,true);
            acquire(index);
            return;
        }
        if(root && root->isVisible()) {
            if(!panel.layoutIndependent && !panel.nativeUtility())hooks.prepareSizing(root);
            if(panel.name=="widgetEditSourcePlayer" && prepareSourceViewer(root,surface)) {
                wait(index,root,1000);
                return;
            }
            const bool needsReveal=surface?!surface->isVisible():restoring;
            if(needsReveal && !panel.toggle.isEmpty() && setNativePanelVisibility(root->window(),panel.toggle,true,surface)) {
                // Index may hide again on the next queued native update.
                surface=panelSurface(root,panel.name);
                if(!surface || !surface->isVisible()) {
                    wait(index,root,restoring?10000:1000);
                    return;
                }
            }
        }
        acquire(index);
    }
private:
    Hooks hooks;
    InputCustomizationPanel &input;
    ColorManagerPanel &colors;
#if defined(OPENGATE_INPUT_CUSTOMIZATION_PREVIEW) && defined(Q_OS_MAC) && defined(__arm64__)
    TrackpadGestureMonitorPanel &monitor;
#endif
    void acquire(int index) {
        if(hooks.stopping())return;
        auto &p=hooks.target(index);
        auto *root=hooks.page();
        QWidget *target = panelSurface(root, p.name);
        logEvent(QStringLiteral("panel.undock.preconditions"), {{"panel", p.name},
            {"page_found", bool(root)}, {"page_visible", root && root->isVisible()}, {"target_found", bool(target)},
            {"target_visible", target && target->isVisible()}, {"target_in_page", root && target && root->isAncestorOf(target)}});
        if (p.name == QLatin1String("widgetEditSourcePlayer")) target = sourceViewerSurface(target);
        const QSize nativeSize = target ? target->size() : QSize();
        QWidget *managedOwner=hooks.ownerFor(target);
        logEvent("panel.undock.scope",{{"panel",p.name},{"managed_owner",widgetState(managedOwner)},
            {"accepted",panelInManagedScope(target,root,managedOwner)}});
        const bool staged=hooks.restoringWorkspace() && hooks.required(p.name);
        const QString error = p.contents ? p.session->undockContents(target, root, p.label,managedOwner,staged) :
            p.session->undock(target, root, p.label, p.name == QLatin1String("widgetEditSourcePlayer") ||
                p.nativeUtility() || p.name == InputCustomizationPanel::id(), staged, managedOwner);
        if (error.isEmpty()) {
            hooks.reserve(p.session->nativeOwnerWindow());
            p.session->window()->setObjectName(QStringLiteral("unboundFloating_") + p.name);
            p.desired = true;
            const bool gesture=hooks.dragging(p.name);
            if (!gesture && p.label.endsWith("Toolbar")) {
                auto frame = p.session->floatingGeometry();
                frame.setSize(QSize(qMax(320, nativeSize.width()), qMax(64, nativeSize.height()+28)));
                p.session->setFloatingGeometry(frame);
            }
            const QRect position = WorkspaceSettings::rectangle(p.saved);
            if (!gesture && position.isValid()) p.session->setFloatingGeometry(position);
            if (!gesture) p.session->restoreWindowMaximized(p.saved["maximized"].toBool());
            if(p.saved.contains("display")&&DisplayPlacement::match(p.saved,workspaceDisplays())<0)
                p.saved["display_fallback"]=DisplayPlacement::rect(p.session->floatingGeometry());
            p.session->restoreInterfaceState(p.saved);
            p.session->setPinned(p.name=="unboundWorkspaceToolbar" ? p.saved["toolbar_float_pinned"].toBool(true) : p.saved["pinned"].toBool());
            if (p.saved["hidden"].toBool()) p.session->setHiddenByUser(true);
        }
        hooks.complete(index,root,error);
    }
    void wait(int index,QWidget *root,int timeout) {
        auto &panel=hooks.target(index);
        panel.waiting=true;
        hooks.update(index);
        const unsigned version=++panel.version;
        const auto current=[this,index,version] {
            return !hooks.stopping() && hooks.target(index).version==version;
        };
        new SurfaceReadiness(hooks.owner,root,current,[this,index] {
            auto *page=hooks.page();
            const auto &name=hooks.target(index).name;
            auto *surface=panelSurface(page,name);
            if(name=="widgetEditSourcePlayer")surface=sourceViewerSurface(surface);
            return page && page->isVisible() && surface && surface->isVisible();
        },[this,index,current](bool ready) {
            if(!current())return;
            auto &panel=hooks.target(index);
            logEvent("panel.undock.readiness",{{"panel",panel.name},{"ready",ready}});
            panel.waiting=false;
            if(!ready) {
                hooks.timedOut(index,panel.label+": native surface did not become visible.");
                return;
            }
            acquire(index);
        },timeout);
    }
};
}
