// SPDX-License-Identifier: MIT
#pragma once
#include "nativeimageverification.h"
#include "../../core/nativecommanddispatch.h"
#include "../../core/panelancestry.h"

namespace Unbound {
// Owns the native Go to Mouse Pointer begin/reset pair for the focused surface;
// command mapping, cursor-coordinate preparation and profile state belong to callers.
class MacNativePointerCommand {
public:
    using Command=NativeCommandIdentity::Command;
    using Result=NativeCommandDispatch::Result;
    using Status=NativeCommandDispatch::Status;
    using Address=std::uintptr_t;
    enum class Family { Timeline, Viewer };
    struct Target {
        Family family=Family::Timeline;
        QPointer<QObject> owner;
        QPointer<QWidget> surface;
    };
    struct Port {
        std::function<bool()> verified;
        std::function<Target()> select;
        std::function<QString(const Target &)> eligible;
        std::function<bool(const Target &)> idle;
        std::function<void(const Target &)> begin,end;
    };
    explicit MacNativePointerCommand(Port port=nativePort()):port(std::move(port)) {}
    static bool handles(const Command &command) {
        return !command.id.isEmpty() && command.context.id.isEmpty() &&
            command.nativeId==QStringLiteral("controlGoToMousePointer");
    }
    // Saving a mapping while customization owns focus must not reject a known
    // command. Disabled means the verified capability awaits a usable surface.
    Result inspect(const Command &command) const {
        if(!guiThread())return outcome(Status::Unavailable,"native-command-requires-gui-thread");
        const auto adapter=port;const auto retained=invoking;
        if(*retained)return outcome(Status::Unavailable,"native-command-reentrant");
        Guard guard{retained};*retained=true;
        return resolve(command,adapter,false).result;
    }
    Result execute(const Command &command) const {
        if(!guiThread())return outcome(Status::Unavailable,"native-command-requires-gui-thread");
        // Copy every dependency before any injected/native callback: eligibility
        // can dispose the dispatcher just as invocation can.
        const auto adapter=port;const auto retained=invoking;
        if(*retained)return outcome(Status::Unavailable,"native-command-reentrant");
        Guard guard{retained};*retained=true;
        auto selected=resolve(command,adapter,true);
        if(selected.result.status!=Status::Supported)return selected.result;
        const auto target=selected.target;
        const bool hadSurface=bool(target.surface);
        // Eligibility callbacks may change focus or destroy the owner. Recheck
        // the same selection immediately before entering native code.
        const auto current=adapter.select();
        if(!same(target,current))return outcome(Status::Unavailable,"native-pointer-target-changed");
        const auto reason=adapter.eligible(target);
        if(!reason.isEmpty())return outcome(Status::Unavailable,reason);
        if(!target.owner || !adapter.idle(target))return outcome(Status::Unavailable,"native-pointer-scrub-already-active");
        const auto finalTarget=adapter.select();
        if(!same(target,finalTarget) || (hadSurface && !target.surface))
            return outcome(Status::Unavailable,"native-pointer-target-changed");
        bool failed=false;
        try {adapter.begin(target);}catch(...) {failed=true;}
        // Never reset a replacement focus target or an already-owned native
        // scrub. This original QObject was idle when this invocation began.
        if(!target.owner)return outcome(Status::Unavailable,"native-pointer-target-destroyed");
        try {adapter.end(target);}catch(...) {return outcome(Status::Unavailable,"native-pointer-cleanup-failed");}
        if(!target.owner)return outcome(Status::Unavailable,"native-pointer-target-destroyed");
        if(!adapter.idle(target))return outcome(Status::Unavailable,"native-pointer-cleanup-incomplete");
        if(failed)return outcome(Status::Unavailable,"native-pointer-invocation-failed");
        return outcome(Status::Invoked,"native-pointer-command-paired");
    }
private:
    struct Guard {std::shared_ptr<bool> value;~Guard(){*value=false;}};
    struct Selection {Result result;Target target;};
    Port port;
    std::shared_ptr<bool> invoking=std::make_shared<bool>(false);
    static bool guiThread() {return qApp && QThread::currentThread()==qApp->thread();}
    static Result outcome(Status status,const QString &reason) {Result r;r.status=status;r.reason=reason;return r;}
    static bool same(const Target &a,const Target &b) {
        return a.owner && a.owner==b.owner && a.surface==b.surface && a.family==b.family;
    }
    static Selection resolve(const Command &command,const Port &adapter,bool executing) {
        Selection selected;
        const auto fail=[&](Status status,const QString &reason){selected.result=outcome(status,reason);return selected;};
        if(!handles(command))return fail(Status::Unsupported,"native-pointer-command-unsupported");
        if(!adapter.verified || !adapter.verified())return fail(Status::Unavailable,"native-command-image-unverified");
        if(!adapter.select || !adapter.eligible || !adapter.idle || !adapter.begin || !adapter.end)
            return fail(Status::Unavailable,"native-pointer-adapter-unavailable");
        const auto inactive=executing?Status::Unavailable:Status::Disabled;
        selected.target=adapter.select();
        if(!selected.target.owner)return fail(inactive,"native-pointer-focus-unsupported");
        const auto reason=adapter.eligible(selected.target);
        if(!reason.isEmpty())return fail(inactive,reason);
        if(!selected.target.owner || !adapter.idle(selected.target))return fail(inactive,"native-pointer-scrub-already-active");
        return fail(Status::Supported,"native-pointer-command-resolved");
    }
    template<class T> static bool read(Address address,T &value) {
        return MacNativeImageVerification::copyMemory(address,&value,sizeof(value));
    }
    static Address relocated(Address address) {return MacNativeImageVerification::supportedImage().slide+address;}
    static bool codeVerified() {
        if(!MacNativeImageVerification::supportedImage().valid)return false;
        static const bool valid=[] {
            struct Range {Address address;int size;const char *hash;};
            const Range ranges[]{
                {0x10499fb6cULL,1392,"d33c94efe6152bec149d01c06d2bfb8043bfc685b539f97b1caae5ea69bf8182"},
                {0x1049a98c0ULL,164,"ff106fea2a27522b8515f10171de8f438e1f782691d242d11c69391538646bb4"},
                {0x1049a9964ULL,988,"8cd2f347be33a509ef40090326165dfe65e795f15213a39c6c96bbf3be7373f8"},
                {0x104332ff4ULL,300,"4b68e50cc60043b9db3a9dcd545676ed5429e85c0737365514afa693de126a7c"},
                {0x104333120ULL,108,"e725e811f8725b038946ee89698ccfacbd92ae5b05340a4cf8fd9834c8dc1097"},
                {0x1043328f0ULL,924,"998ad41fbb885192cce0c961e298fcecec0c93611b267e0b01a74e70d4d3fd48"},
                {0x1004bc288ULL,288,"d4ebba754cf749289000b0f0517b45a905bf8dd42464abab0d722edd32f4fcef"},
                {0x105770ae0ULL,196,"89b62dec16c0cbd1255bcea8f718cad6501fa53b6ad4dfd92c7bd7fcafec74b4"},
                {0x10129c368ULL,372,"9a3c29eba23d34053ff1fd5ff64c7dd9c996b9fc3416fd6ef52b85d4ce9795a1"}};
            for(const auto &range:ranges) {
                QByteArray bytes(range.size,Qt::Uninitialized);
                if(!MacNativeImageVerification::copyMemory(relocated(range.address),bytes.data(),bytes.size()) ||
                   QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
            }
            return true;
        }();
        return valid;
    }
    static bool nativeOwner(const Target &target) {
        if(!target.owner)return false;
        const bool timeline=target.family==Family::Timeline;
        if(QByteArray(target.owner->metaObject()->className())!=
            (timeline?QByteArrayLiteral("UiTiSequenceScene"):QByteArrayLiteral("UiPlayerWidgetImp")))return false;
        Address vptr=0;
        return read(Address(target.owner.data()),vptr) &&
            vptr==relocated(timeline?0x11d475f20ULL:0x11d454288ULL);
    }
    static Target focusedTarget() {
        QSet<QWidget *> visited;
        for(auto widget=QApplication::focusWidget();widget && visited.size()<64 && !visited.contains(widget);widget=panelParent(widget)) {
            visited.insert(widget);
            if(auto view=qobject_cast<QGraphicsView *>(widget)) {
                Target target{Family::Timeline,view->scene(),view};
                if(nativeOwner(target))return target;
            }
            Target target{Family::Viewer,widget,widget};
            if(nativeOwner(target))return target;
        }
        return {};
    }
    static bool currentTimeline(QObject *owner) {
        // Read the already initialized UiService holder, never initialize the
        // native singleton or infer the current scene from an arbitrary view.
        Address holder=0,service=0,session=0;unsigned char ready=0;
        if(!read(relocated(0x11d2b3088ULL),holder) || !read(holder,ready) || !(ready&1) ||
           !read(holder+8,service) || !service || !read(service+0x48,session) || !session)return false;
        return reinterpret_cast<QObject *(*)(void *)>(relocated(0x105770ae0ULL))(reinterpret_cast<void *>(session))==owner;
    }
    static QString eligible(const Target &target) {
        if(!nativeOwner(target) || !target.surface)return QStringLiteral("native-pointer-owner-unverified");
        if(!same(target,focusedTarget()))return QStringLiteral("native-pointer-focus-changed");
        if(QApplication::applicationState()==Qt::ApplicationInactive || QApplication::activePopupWidget() ||
           QApplication::activeModalWidget() || !target.surface->isVisible() || !target.surface->isEnabled() ||
           !QApplication::activeWindow() || QApplication::activeWindow()!=target.surface->window())
            return QStringLiteral("native-pointer-surface-unavailable");
        if(reinterpret_cast<bool (*)(bool)>(relocated(0x10129c368ULL))(true))
            return QStringLiteral("native-pointer-native-edit-active");
        if(target.family==Family::Timeline) {
            Address weak=0,view=0;int strong=0;const auto owner=Address(target.owner.data());
            if(!currentTimeline(target.owner) || !read(owner+0x50,weak) || !weak || !read(weak+4,strong) || strong<=0 ||
               !read(owner+0x58,view) || view!=Address(target.surface.data()))return QStringLiteral("native-pointer-timeline-changed");
        }
        return {};
    }
    static bool idle(const Target &target) {
        if(!nativeOwner(target))return false;
        const bool timeline=target.family==Family::Timeline;
        unsigned char active=1,scrubbing=1,suppressed=1;int key=0,modifiers=-1;
        if(!read(relocated(timeline?0x11dea2e79ULL:0x11de86ff0ULL),active) || active ||
           !read(relocated(timeline?0x11d7d3720ULL:0x11d7b9db0ULL),key) || key!=-1 ||
           !read(relocated(timeline?0x11dea2e7cULL:0x11de86fecULL),modifiers) || modifiers)return false;
        return !timeline || (read(Address(target.owner.data())+0x678,scrubbing) && !scrubbing &&
            read(relocated(0x11dea2e78ULL),suppressed) && !suppressed);
    }
    static Port nativePort() {
        Port result;result.verified=codeVerified;result.select=focusedTarget;result.eligible=eligible;result.idle=idle;
        result.begin=[](const Target &target) {
            const auto address=target.family==Family::Timeline?0x10499fb6cULL:0x104332ff4ULL;
            reinterpret_cast<void (*)(QObject *,void *)>(relocated(address))(target.owner,nullptr);
        };
        result.end=[](const Target &target) {
            if(target.family==Family::Timeline)
                reinterpret_cast<void (*)(QObject *)>(relocated(0x1049a98c0ULL))(target.owner);
            else reinterpret_cast<void (*)(QObject *,bool)>(relocated(0x104333120ULL))(target.owner,false);
        };
        return result;
    }
};
}
