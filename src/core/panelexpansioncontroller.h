// SPDX-License-Identifier: MIT
#pragma once
#include "panelexpansion.h"
#include "panelexpansionconstraints.h"
#include "nativepanelexpansion.h"
#include "panelgeometrytransition.h"
#include "panelsession.h"
#include "panelgroup.h"
#include "surfacereadiness.h"
#include "workspacesettings.h"
#include <QWindow>

namespace Unbound {
// Owns one reversible expansion transaction, including readiness cancellation
// and original presentation. Manager supplies transitions, not internal state.
class PanelExpansionController : public QObject {
public:
    explicit PanelExpansionController(QObject *owner) : QObject(owner),motion(this) {}
    struct Target {
        int index=-1;
        QString name;
        ManagedPanelSession *session=nullptr;
        QPointer<QWidget> workspace;
        QPointer<QWidget> nativePanel;
        PanelGroup *group=nullptr;
        QJsonObject saved,native;
        bool floatingScreen=false,reveal=true;
        std::function<bool()> pending;
        std::function<void()> undock,cancelPending,restored;
        std::function<void(QJsonObject)> restoreSaved;
        std::function<QString(QJsonObject)> restoreNative;
    };
    std::function<bool()> running;
    std::function<void(int)> update;
    std::function<void()> save,presentationChanged;
    std::function<void(QString)> report;
    std::function<QRect(QWidget *)> contentBounds;
    QWidget *workspace() const {return current>=0?target.workspace.data():nullptr;}
    bool refreshGeometry(bool animated=false) {
        if(returning || preparing)return true;
        auto window=current>=0?host():nullptr;if(!window)return true;
        // A standalone primary surface already fills its own workspace. Its
        // layout expands/reclaims content when bands are hidden or shown; never
        // resize that window into its own child rectangle (recursive shrinking).
        const bool standalone=target.floatingScreen && wasFloating && !wasGrouped;
        if(target.workspace==window)return true;
        const auto margins=window->isWindow() && window->windowHandle()?window->windowHandle()->frameMargins():QMargins();
        QRect bounds;
        if(contentBounds && !standalone) {
            if(!target.workspace){if(report)report(QStringLiteral("The original workspace is no longer available."));return false;}
            bounds=contentBounds(target.workspace);
        } else {
            // An existing independent float expands on its own screen. Native
            // and grouped panels continue using their workspace content bounds.
            auto screen=window->screen();if(!screen)screen=QApplication::primaryScreen();
            if(screen)bounds=screen->availableGeometry();
        }
        if(!bounds.isEmpty())bounds=bounds.adjusted(margins.left(),margins.top(),-margins.right(),-margins.bottom());
        if(bounds.isEmpty()){report(QStringLiteral("The workspace content area is unavailable for this panel."));return false;}
        if(!window->isWindow() && window->parentWidget())
            bounds.moveTopLeft(window->parentWidget()->mapFromGlobal(bounds.topLeft()));
        if(window->geometry()!=bounds) {
            if(!motion.active() || motion.destination()!=bounds)motion.start(window,bounds,{},animated && !directGroupedResize);
            if (nativeExpansion.surface()) nativeExpansion.fit();
            logEvent("panel.expand.bounds",{{"panel",target.name},{"x",bounds.x()},{"y",bounds.y()},{"width",bounds.width()},{"height",bounds.height()},{"scope",standalone?"floating-screen":contentBounds?"workspace-viewport":"legacy-screen"}});
        }
        return true;
    }
    int index() const { return current; }
    bool retainsExpansionOnHide(int index) const {
        return current==index && target.floatingScreen && wasFloating && !wasGrouped;
    }
    void close(int index) {
        if(current!=index)return;
        if(retainsExpansionOnHide(index)) {
            target.session->setHiddenByUser(true);
            // Hidden independent panels retain their preference in the existing
            // snapshot, not ownership of the shared temporary-expansion slot.
            restore(true);
        } else restore();
    }
    void abandonForQuit() {
        if (nativePage) nativePage->removeEventFilter(this);
        nativePage = nullptr;
        nativeExpansion.abandonForQuit();
        motion.cancel();returning=false;preparing=false;
        ++version; current=-1; target={}; originalGroup=nullptr; originalGroupState={};
        constraints.abandonForQuit(); priority.abandonForQuit();
    }
    void sessionInactive(int index) { if (current==index) {motion.cancel();returning=false;preparing=false;constraints.restore();priority.restore();current=-1;} }
    QJsonObject panelSnapshot(int index,const QJsonObject &value) const {
        if(current!=index)return value;
        auto original=target.saved;
        // Expansion preserves placement, not changes the user makes to the
        // panel's content presentation while it is expanded.
        const auto presentation=target.session->interfaceState();
        for(auto it=presentation.begin();it!=presentation.end();++it)original[it.key()]=it.value();
        if(retainsExpansionOnHide(index)) {
            original["expanded"]=true;
            original["hidden"]=target.session->hiddenByUser();
        }
        return original;
    }
    QJsonObject groupSnapshot(PanelGroup *group) const
    { return current>=0 && group==originalGroup ? originalGroupState : group->snapshot(); }
    QJsonObject nativeSnapshot(const QJsonObject &value) const
    { return current>=0 && !target.native.isEmpty() ? target.native : value; }
    void begin(Target value,QWidget *page)
    {
        motion.cancel();returning=false;preparing=true;originalBounds={};
        UiWorkTiming timing("panel.expand.begin",value.workspace);
        target=std::move(value);
        if(target.floatingScreen)target.saved["expanded"]=false;
        originalOffset=target.session->overflowOffset();
        wasFloating=target.session->active(); wasGrouped=target.session->grouped();
        originalGroup=target.group;
        originalGroupState=originalGroup ? originalGroup->snapshot() : QJsonObject();
        if (target.nativePanel) {
            const auto bounds = contentBounds && target.workspace ? contentBounds(target.workspace) : QRect{};
            preparing = false;
            if (!nativeExpansion.begin(target.nativePanel, page, bounds)) {
                report(QStringLiteral("This panel cannot expand in Native Edit."));
                return;
            }
            current = target.index;
            ++version;
            constraints.acquire(target.name, host());
            priority.foreground(host());
            nativePage = page;
            nativePage->installEventFilter(this);
            update(current);
            logEvent("panel.expand", {{"panel",target.name},{"scope","native-edit-child"}});
            return;
        }
        // A grouped panel is already inside the workspace window. Prepare
        // its final size before exposing the borrowed surface so native
        // viewers and toolbars never lay out at intermediate animation sizes.
        // Independent floating windows retain their geometry transition.
        QRect initialBounds;
        if(wasGrouped && target.workspace && contentBounds) {
            initialBounds=contentBounds(target.workspace);
            if(initialBounds.isValid())initialBounds.moveTopLeft(target.session->window()->window()->mapFromGlobal(initialBounds.topLeft()));
        }
        directGroupedResize=initialBounds.isValid();
        if (wasGrouped && !target.session->beginGroupedExpansion(initialBounds)) {preparing=false;return;}
        if(auto window=host())originalBounds=window->geometry();
        current=target.index; const unsigned request=++version;
        if (!wasFloating) target.undock();
        const auto complete=[this,request](bool ready) {
                if (current!=target.index || request!=version) return;
                auto window=host();
                UiWorkTiming timing("panel.expand.present",window);
                if (!ready || !window) {
                    logEvent("panel.expand.failed",{{"panel",target.name},{"reason","surface-not-ready"}});
                    restore(); report(QStringLiteral("Could not expand the panel; its previous arrangement was restored."));
                    return;
                }
                if(originalBounds.isEmpty())originalBounds=window->geometry();
                constraints.acquire(target.name,window);
                const bool hidden=!target.reveal && target.session->hiddenByUser();
                priority.foreground(window,!hidden);
                // Expansion changes geometry, not the panel's door state. A
                // redundant setter broadcasts a full workspace refresh on the
                // GUI thread, consuming most of the animation's duration.
                if(target.session->hiddenByUser()!=hidden || (!hidden && !window->isVisible()))
                    target.session->setHiddenByUser(hidden,!hidden);
                update(target.index);
                if(presentationChanged)presentationChanged();
                // Band callbacks may request geometry synchronously. Hold them
                // during preparation, then animate once to the settled bounds.
                preparing=false;
                if(!refreshGeometry(target.reveal)){restore();return;}
                logEvent("panel.expand",{{"panel",target.name},{"originally_floating",wasFloating}});
            };
        const auto ready=[this] {return target.session->active() && !target.pending() && host();};
        if(ready())complete(true);
        else new SurfaceReadiness(this,page,
            [this,request] {return current==target.index && request==version && running();},ready,complete);
        update(target.index);
    }
    // Only the user's repeated maximize command animates the return. Ownership
    // recovery, page changes, close and preset loading still restore immediately.
    void toggleReturn() {
        if(current<0)return;
        if(returning){motion.cancel();returning=false;refreshGeometry(true);return;}
        if(directGroupedResize || nativeExpansion.surface()){restore();return;}
        auto window=host();
        if(!window || originalBounds.isEmpty()){restore();return;}
        returning=true;
        motion.start(window,originalBounds,[this]{restore();});
    }
    void restore(bool retainIndependentExpansion=false)
    {
        motion.cancel();returning=false;preparing=false;
        if (current<0) return;
        UiWorkTiming timing("panel.expand.restore",host());
        if (nativeExpansion.surface()) {
            constraints.restore();
            priority.restore();
            if (!nativeExpansion.restore()) {
                report(QStringLiteral("The original Native Edit slot changed."));
                return;
            }
            if (nativePage) nativePage->removeEventFilter(this);
            nativePage = nullptr;
            const int index = current;
            current = -1;
            ++version;
            update(index);
            logEvent("panel.expand.restore", {{"panel",target.name},{"scope","native-edit-child"},{"success",true}});
            return;
        }
        if(retainsExpansionOnHide(current)) {
            target.saved["hidden"]=target.session->hiddenByUser();
            target.saved["expanded"]=retainIndependentExpansion;
        }
        const int index=current; constraints.restore();priority.restore(); ++version; current=-1;
        target.cancelPending(); QString error;
        bool groupRebuilt=false;
        if (wasGrouped) {
            target.session->endGroupedExpansion();
            // Borrowing one leaf's content does not necessarily change its
            // retained group. Rebuilding an identical tree reparents every leaf
            // and recreates tabs/splitters on each maximize/restore pair.
            if (originalGroup && originalGroup->active() && originalGroup->snapshot()!=originalGroupState)
                groupRebuilt=originalGroup->restore(originalGroupState);
        }
        originalGroup=nullptr;
        if (target.session->active()) {
            target.session->setFloatingGeometry(WorkspaceSettings::rectangle(target.saved));
            const bool hidden=target.saved["hidden"].toBool();
            if(target.session->hiddenByUser()!=hidden)
                target.session->setHiddenByUser(hidden);
            if (!wasFloating) error=target.session->dock();
        }
        target.restoreSaved(target.saved);
        if (!target.native.isEmpty()) {
            const auto nativeError=target.restoreNative(target.native);
            if (!nativeError.isEmpty()) error=nativeError;
            target.native={};
        }
        target.session->restoreOverflowOffset(originalOffset);
        target.restored();
        update(index); save();if(presentationChanged)presentationChanged();
        logEvent("panel.expand.restore",{{"panel",target.name},{"success",error.isEmpty()},{"error",error},{"group_rebuilt",groupRebuilt}});
        if (!error.isEmpty()) report(error);
    }
protected:
    bool eventFilter(QObject *object, QEvent *event) override {
        if (object == nativePage && event->type() == QEvent::Resize)
            QTimer::singleShot(0, this, [this] { if (nativeExpansion.surface()) refreshGeometry(); });
        return false;
    }
private:
    QWidget *host() const {
        if (auto *embedded = nativeExpansion.surface()) return embedded;
        return wasGrouped ? target.session->expandedWindow() : target.session->window();
    }
    NativePanelExpansion nativeExpansion;
    QPointer<QWidget> nativePage;
    Target target;
    int current=-1;
    unsigned version=0;
    bool wasFloating=false,wasGrouped=false;
    QPoint originalOffset;
    QPointer<PanelGroup> originalGroup;
    QJsonObject originalGroupState;
    QRect originalBounds;
    bool returning=false,preparing=false,directGroupedResize=false;
    PanelGeometryTransition motion;
    PanelExpansion priority;
    PanelExpansionConstraints constraints;
};
}
