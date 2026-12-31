// SPDX-License-Identifier: MIT
#pragma once
#include "nativeworkspacebinding.h"
#include "workspacesettings.h"
#include <QElapsedTimer>
#include <algorithm>

namespace Unbound {
// Workspace restore sequencing only. UI preference application and individual
// panel transitions remain explicit callbacks owned by their respective layers.
class WorkspaceRestoration : public QObject {
public:
    explicit WorkspaceRestoration(QObject *owner) : QObject(owner) {}
    struct Panel { QString name; QJsonObject saved; bool desired=false; ManagedPanelSession *session=nullptr; };
    struct ResumeResult { QString error; bool prepared=false; };
    std::function<bool()> running;
    std::function<QJsonObject()> checkpoint;
    std::function<QString(const QJsonObject &)> validate,apply;
    std::function<QString()> dock;
    std::function<bool(const QJsonObject &,const QJsonObject &)> canRetain;
    std::function<void()> resume;
    std::function<QStringList()> unavailable;
    std::function<bool()> groupsPending;
    std::function<void(QString)> report;
    std::function<void()> committed;
    bool active() const { return !restoringId.isEmpty(); }
    bool savingBlocked() const { return active() || checkpointBlocked; }

    void preset(const QJsonObject &entry,bool pageReady)
    {
        UiWorkTiming timing("workspace.preset.dispatch",nullptr);
        logEvent("button.click",{{"action","arrangement-restore"},{"panel",""}});
        if (entry.isEmpty()) { report("Select a saved arrangement first."); return; }
        if (!pageReady) { report("Open the Edit page to restore an arrangement."); return; }
        restore(entry["workspace"].toObject(),entry["id"].toString());
    }
    void workingView(const QJsonObject &value) {
        if (!value.isEmpty()) restore(value,QStringLiteral("edit-working-view"));
    }
private:
    void restore(const QJsonObject &value,const QString &id) {
        const auto validation=validate(value);
        if (!validation.isEmpty()) {
            report(validation); logEvent("workspace.native-plan.failed",{{"error",validation},{"stage","preset-preflight"}}); return;
        }
        QElapsedTimer started;started.start();
        const auto fallback=checkpoint?checkpoint():QJsonObject();
        cancel();
        elapsed=started;
        previous=fallback;
        restoringId=id;
        const bool retained=canRetain && canRetain(previous,value);
        logEvent("workspace.preset.strategy",{{"id",restoringId},{"retained",retained}});
        const auto blocked=retained?QString():dock();
        if (!blocked.isEmpty()) {
            report("Could not restore: a panel could not be docked safely.");
            logEvent("arrangement.restore.failed",{{"panel",blocked}}); cancel();checkpointBlocked=true; return;
        }
        const auto error=apply(value);
        if (!error.isEmpty()) { failPreset(error); return; }
        logEvent("arrangement.restore.request",{{"id",restoringId}});
        resume();
        finishPreset();
    }
public:
    ResumeResult native(QWidget *root,NativeWorkspaceBinding *binding,const QList<Panel> &panels,
                        const std::function<void(int)> &request)
    {
        const auto token=++generation;
        const auto error=binding->preparePending(root);
        if (!error.isEmpty()) return {error,false};
        if (!binding->pendingPositionsReady()) return {{},true};
        const auto anchors=binding->pendingFloatingAnchors();
        for (const auto &panel:panels) if (anchors.contains(panel.name) && panel.session->active()) {
            const auto geometry=WorkspaceSettings::rectangle(panel.saved);
            if (geometry.isValid()) panel.session->setFloatingGeometry(geometry);
            panel.session->setPinned(panel.saved["pinned"].toBool());
            panel.session->setHiddenByUser(panel.saved["hidden"].toBool(),false);
        }
        // Snapshot native ancestry before any transfer. A staged parent is
        // intentionally hidden: acquire its requested descendants first or
        // their native visibility/readiness checks can never succeed (Mixer
        // lives inside Timeline). Equal-depth panels retain registration order.
        QList<QPair<int,int>> acquisition;
        for(int i=0;i<panels.size();++i)if(panels[i].desired && !panels[i].session->active()) {
            int depth=0;
            for(auto widget=panelSurface(root,panels[i].name);widget;widget=widget->parentWidget())++depth;
            acquisition.append({i,depth});
        }
        std::stable_sort(acquisition.begin(),acquisition.end(),[](const auto &a,const auto &b){return a.second>b.second;});
        // Native toggles may be mutually exclusive. Complete each acquisition
        // before requesting another, including during asynchronous readiness.
        for(const auto &entry:acquisition) {
            const int i=entry.first;
            request(i);
            if(token!=generation)return {{},false};
            // Continue immediately when native activation completed inline.
            // Yield only for a surface that actually needs asynchronous readiness.
            if(!panels[i].session->active())return {{},true};
        }
        // A synchronous acquisition failure may already have started rollback.
        // Never mount or finish the superseded request after that callback.
        if(token!=generation)return {{},false};
        const auto nativeError=binding->restoreReady(root); binding->refreshNativeTargets(root);
        return {nativeError,true};
    }
    void settled(bool groups,bool background,std::function<void()> restoreGroups,std::function<void()> hideBackground)
    {
        const auto token=++generation;
        // Group restoration already checks that every required session exists.
        // Wait only for the current dispatch to unwind, not an arbitrary delay.
        QTimer::singleShot(0,this,[this,token,groups,background,restoreGroups,hideBackground] {
            if(token!=generation || !running())return;
            if(groups)restoreGroups();
            // Restoring a group can complete/cancel the preset. Never run a
            // stale background operation after that ownership transition.
            if(token==generation && running() && background)hideBackground();
        });
    }
    bool failPreset(const QString &error) {
        if(!active())return false;
        ++generation;
        if(rollingBack) {
            const auto id=restoringId;
            const auto cleanup=dock();
            report(QStringLiteral("Could not restore the previous workspace: ")+error);
            logEvent("arrangement.restore.rollback.failed",{{"id",id},{"error",error},{"cleanup_error",cleanup}});
            cancel();checkpointBlocked=true;return true;
        }
        failure=error;rollingBack=true;
        const auto dockError=dock();
        const auto applyError=dockError.isEmpty()&&!previous.isEmpty()?apply(previous):QString();
        logEvent("arrangement.restore.failed",{{"id",restoringId},{"error",error},{"rollback_started",dockError.isEmpty()&&applyError.isEmpty()&&!previous.isEmpty()}});
        if(!dockError.isEmpty() || !applyError.isEmpty() || previous.isEmpty()) {
            report(QStringLiteral("Could not restore arrangement: ")+error);
            logEvent("arrangement.restore.rollback.failed",{{"id",restoringId},{"error",dockError+applyError}});
            cancel();checkpointBlocked=true;return true;
        }
        report(QStringLiteral("Could not restore arrangement: ")+error+" Restoring previous workspace…");
        resume();finishPreset();
        return true;
    }
    void finishPreset() {
        if(!active())return;
        const auto missing=unavailable();
        if(groupsPending()) { report(rollingBack?QStringLiteral("Could not restore arrangement: ")+failure+" Restoring previous workspace…":QStringLiteral("Restoring arrangement…"));return; }
        if(!missing.isEmpty()) { report(QStringLiteral("Unavailable: ")+missing.join(", "));return; }
        if(rollingBack) {
            report(QStringLiteral("Could not restore arrangement: ")+failure+" Previous workspace restored.");
            logEvent("arrangement.restore.rollback",{{"id",restoringId},{"complete",true},{"transaction_ms",elapsed.nsecsElapsed()/1000000.0}});
        } else {
            report("Arrangement restored.");
            // Transaction completion includes asynchronous acquisition waits;
            // this is not a claim about the compositor's first presented frame.
            logEvent("arrangement.restore",{{"id",restoringId},{"unavailable",""},{"complete",true},{"transaction_ms",elapsed.nsecsElapsed()/1000000.0}});
        }
        cancel();if(committed)committed();
    }
    void cancel() { ++generation;restoringId.clear();previous={};rollingBack=false;failure.clear();checkpointBlocked=false; }

private:
    unsigned generation=0;
    QString restoringId,failure;
    bool rollingBack=false,checkpointBlocked=false;
    QJsonObject previous;
    QElapsedTimer elapsed;
};
}
