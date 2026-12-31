// SPDX-License-Identifier: MIT
#pragma once
#include "../platform/nativecommandidentity.h"
#include "nativecommandactivity.h"
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QPointer>
#include <QSet>
#include <QThread>
#include <functional>
#include <memory>

namespace Unbound {
// Resolves a verified catalog descriptor to an existing native Application menu
// action. Native routing stays on QAction; binding scope and input ownership are
// caller responsibilities. Context-specific dispatch is explicitly unavailable.
class NativeCommandDispatch {
public:
    using Command=NativeCommandIdentity::Command;
    enum class Status { Supported, Unsupported, Unavailable, Disabled, Ambiguous, Invoked };
    struct Candidate { QPointer<QAction> action; QPointer<QMenu> menu; };
    struct Diagnostic {
        QString actionClass, actionName, menuClass, menuName, ownerClass, ownerName, rejection;
        bool enabled=false, visible=false, member=false, native=false;
        int shortcutContext=0;
    };
    struct Result {
        Status status=Status::Unavailable;
        QString reason;
        QList<Diagnostic> candidates;
        int candidateCount=0;
        bool diagnosticsTruncated=false, actionRetained=false;
    };
    using Candidates=std::function<QList<Candidate>()>;
    using ImageValidator=std::function<bool()>;
    using NativeOwner=std::function<bool(QAction *,QMenu *)>;

    explicit NativeCommandDispatch(ImageValidator image={}, Candidates candidates={}, NativeOwner owner={})
        : imageVerified(std::move(image)), provide(std::move(candidates)), nativeOwner(std::move(owner)) {}
    // For explicit Qt action IDs only. This path never reads a private
    // command record or calls executable addresses.
    static NativeCommandDispatch menuActions() {
        NativeCommandDispatch dispatch;
        dispatch.menuOnly=true;
        return dispatch;
    }

    static const char *statusName(Status status) {
        switch(status) {
        case Status::Supported:return "supported";
        case Status::Unsupported:return "unsupported";
        case Status::Unavailable:return "unavailable";
        case Status::Disabled:return "disabled";
        case Status::Ambiguous:return "ambiguous";
        case Status::Invoked:return "invoked";
        }
        return "unavailable";
    }
    static bool supports(const Command &command) {
        return !command.id.isEmpty() && !command.nativeId.isEmpty() && command.context.id.isEmpty();
    }
    Result inspect(const Command &command) const { return resolve(command).result; }
    QPointer<QAction> availableAction(const Command &command) const {
        const auto selected=resolve(command);
        return selected.result.status==Status::Supported ? selected.action : QPointer<QAction>{};
    }
    QHash<QString,QPointer<QAction>> availableActions(const QSet<QString> &ids) const {
        QHash<QString,QPointer<QAction>> actions;
        if(!qApp || qApp->thread()!=QThread::currentThread() || ids.isEmpty())return actions;
        const auto candidates=provide ? provide() : menuCandidates(ids);
        for(const auto &id:ids) {
            const auto selected=resolve({id,id,{}},&candidates);
            if(selected.result.status==Status::Supported)actions.insert(id,selected.action);
        }
        return actions;
    }
    Result execute(const Command &command) const {
        return invoke(command, resolve(command));
    }
    // A repeated command can reuse the same validated action during one
    // gesture. Its menu, lifetime and enabled state are checked on every step.
    class Repeated {
        friend class NativeCommandDispatch;
        Candidate target;
        QString id;
    };
    Result repeat(const Command &command, Repeated &binding) const {
        if (!qApp || qApp->thread()!=QThread::currentThread() || *invoking || !supports(command))
            return resolve(command).result;
        if (!menuOnly && (!imageVerified || !imageVerified())) return resolve(command).result;
        if (binding.id!=command.nativeId || !binding.target.action || !binding.target.menu) {
            auto selected=resolve(command);
            if (selected.result.status!=Status::Supported) return selected.result;
            binding.id=command.nativeId;
            binding.target={selected.action,selected.menu};
        }
        Selection selected;
        selected.result.status=Status::Supported;
        selected.action=binding.target.action;
        selected.menu=binding.target.menu;
        return invoke(command,selected);
    }
private:
    struct Selection { Result result; QPointer<QAction> action; QPointer<QMenu> menu; };
    Result invoke(const Command &command, Selection selected) const {
        if(selected.result.status!=Status::Supported)return selected.result;
        const auto action=selected.action;
        const auto menu=selected.menu;
        if(!action || !menu || !menu->actions().contains(action) || action->objectName()!=command.nativeId ||
           helperOwned(action) || helperOwned(menu) || !menu->isEnabled()) {
            selected.result.status=Status::Unavailable;selected.result.reason="native-action-changed";
            return selected.result;
        }
        if(!action->isEnabled() || action->signalsBlocked()) {
            selected.result.status=Status::Disabled;selected.result.reason="native-action-disabled";
            return selected.result;
        }
        // Retain guard state independently: a triggered callback can destroy the
        // coordinator/dispatcher, delete the action, or recursively request a command.
        const auto retainedGuard=invoking;
        struct Guard { std::shared_ptr<bool> state; ~Guard(){*state=false;} } guard{retainedGuard};
        *retainedGuard=true;
        if(auto *activity=NativeCommandActivity::existing())activity->observe(action);
        action->trigger();
        selected.result.status=Status::Invoked;
        selected.result.reason="native-action-triggered";
        selected.result.actionRetained=bool(action);
        return selected.result; // Invocation is not evidence of an application state change.
    }
    ImageValidator imageVerified;
    bool menuOnly=false;
    Candidates provide;
    NativeOwner nativeOwner;
    std::shared_ptr<bool> invoking=std::make_shared<bool>(false);
    static QString token(QString value) {
        value=value.left(96);
        for(auto &c:value)if(c.isNull() || c.category()==QChar::Other_Control)c=QLatin1Char('?');
        return value;
    }
    static bool helperOwned(QObject *object) {
        for(int depth=0;object && depth<64;++depth,object=object->parent()) {
            const auto name=object->objectName();
            if(object->property("unboundOwnMenu").toBool() || name.startsWith("unbound",Qt::CaseInsensitive) ||
               name.startsWith("opengate",Qt::CaseInsensitive))return true;
        }
        return object!=nullptr; // Unexpected ancestry depth is not trusted.
    }
    static QList<Candidate> menuCandidates(const QSet<QString> &ids) {
        QList<Candidate> result;
        for(auto widget:QApplication::allWidgets())if(auto menu=qobject_cast<QMenu *>(widget)) {
            for(auto action:menu->actions()) {
                if(ids.contains(action->objectName()))result.append({action,menu});
                if(result.size()>10000)return result;
            }
        }
        return result;
    }
    Selection resolve(const Command &command, const QList<Candidate> *snapshot=nullptr) const {
        Selection selected;auto &result=selected.result;
        if(!supports(command)) {
            result.status=Status::Unsupported;
            result.reason=command.context.id.isEmpty()?"unverified-native-command-descriptor":"native-context-dispatch-unavailable";
            return selected;
        }
        if(!qApp || QThread::currentThread()!=qApp->thread()) {
            result.reason="native-command-requires-gui-thread";return selected;
        }
        if(*invoking){result.reason="native-command-reentrant";return selected;}
        if(!menuOnly && (!imageVerified || !imageVerified())){result.reason="native-command-image-unverified";return selected;}
        const auto candidates=snapshot ? *snapshot : provide ? provide() : menuCandidates({command.nativeId});
        if(candidates.size()>10000){result.reason="native-command-candidate-limit";return selected;}
        QSet<QAction *> accepted;
        for(const auto &candidate:candidates) {
            auto action=candidate.action;auto menu=candidate.menu;
            if(!action || action->thread()!=qApp->thread() || action->objectName()!=command.nativeId)continue;
            ++result.candidateCount;
            Diagnostic info;
            info.actionClass=token(action->metaObject()->className());info.actionName=token(action->objectName());
            info.enabled=action->isEnabled();info.visible=action->isVisible();info.shortcutContext=int(action->shortcutContext());
            if(auto owner=action->parent()) {info.ownerClass=token(owner->metaObject()->className());info.ownerName=token(owner->objectName());}
            if(menu && menu->thread()==qApp->thread()) {
                info.menuClass=token(menu->metaObject()->className());info.menuName=token(menu->objectName());
                info.member=menu->actions().contains(action);
            }
            if(!info.member)info.rejection="not-menu-member";
            else if(action->menu())info.rejection="submenu-action";
            else if(helperOwned(action) || helperOwned(menu))info.rejection="helper-owned";
            else {
                info.native=nativeOwner ? nativeOwner(action,menu):action->inherits("UiMenuItemAction");
                if(!action || !menu)info.rejection="native-action-destroyed";
                else if(!info.native)info.rejection="native-owner-unverified";
                else if(!menu->actions().contains(action) || action->objectName()!=command.nativeId)info.rejection="native-action-changed";
                else {accepted.insert(action);selected.action=action;selected.menu=menu;}
            }
            if(result.candidates.size()<8)result.candidates.append(info);else result.diagnosticsTruncated=true;
        }
        if(accepted.size()>1){result.status=Status::Ambiguous;result.reason="native-action-ambiguous";return selected;}
        if(accepted.isEmpty() || !selected.action){result.reason="native-action-unavailable";return selected;}
        if(!selected.action->isEnabled() || selected.action->signalsBlocked()) {
            result.status=Status::Disabled;result.reason="native-action-disabled";return selected;
        }
        result.status=Status::Supported;result.reason="native-action-resolved";return selected;
    }
};
}
