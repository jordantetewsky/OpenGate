// SPDX-License-Identifier: MIT
#pragma once
#include "nativecontextsnapshot.h"
#include "nativeimageverification.h"
#include "../../core/nativecommanddispatch.h"

namespace Unbound {
// Invokes one catalog-qualified native connector without the native resolver's
// fallback to another context. Context ownership remains with Resolve.
class MacNativeContextDispatch {
public:
    using Command=NativeCommandIdentity::Command;
    using Result=NativeCommandDispatch::Result;
    using Status=NativeCommandDispatch::Status;
    using Snapshot=MacNativeContextSnapshot::Snapshot;
    using Address=MacNativeContextSnapshot::Address;
    struct Context {
        NativeCommandIdentity::Context active;
        QList<NativeCommandIdentity::Context> linked;
        QStringList priority;
        QString fingerprint,reason;
    };
    struct Port {
        std::function<bool()> verified;
        std::function<Snapshot()> capture;
        std::function<bool(const Snapshot &)> unchanged;
        std::function<bool(Address)> belongs;
        std::function<bool(Address,const QString &)> hasAction,enabled;
        std::function<bool(Address,const QString &,Address,Address)> filter;
        std::function<void(Address,const QString &)> invoke;
    };
    explicit MacNativeContextDispatch(Port port=nativePort()):port(std::move(port)) {}
    static bool supports(const Command &command) {
        return !command.id.isEmpty() && !command.nativeId.isEmpty() && !command.context.id.isEmpty() &&
            command.contextA>=0 && (command.contextB==-1 || command.contextB==command.contextA);
    }
    Context context() const {
        const auto adapter=port;Context result;
        if(!onGuiThread()){result.reason="native-command-requires-gui-thread";return result;}
        if(!adapter.verified || !adapter.verified() || !adapter.capture){result.reason="native-command-image-unverified";return result;}
        const auto snapshot=adapter.capture();result.reason=snapshot.reason;
        if(!result.reason.isEmpty())return result;
        const auto active=snapshot.find(snapshot.active);
        if(!active || !active->active || !snapshot.registry.primary.contains(active->context)) {
            result.reason="native-active-context-unavailable";return result;
        }
        const auto copy=[&](int id) {
            const auto native=snapshot.registry.primary.value(id);
            return NativeCommandIdentity::Context{native.id,native.id.isEmpty()?QStringLiteral("Application"):native.label};
        };
        result.active=copy(active->context);
        // Native owner-map rebuild (0x104d533e4) inserts missing commands in
        // +0x58 list order, then current owner, then +0x60 list order.
        // Preserve that context precedence; the invocation resolver is different.
        auto order=snapshot.before;order.append(snapshot.active);order.append(snapshot.after);
        QByteArray fingerprint;
        QSet<QString> seen;
        for(const auto owner:order) {
            const auto linked=snapshot.find(owner);
            if(!linked || !snapshot.registry.primary.contains(linked->context)) {
                result.reason="native-context-chain-unavailable";result.priority.clear();return result;
            }
            fingerprint.append(QByteArray::number(qulonglong(owner),16)).append(':');
            if(!linked->active)continue;
            if(!adapter.belongs || !adapter.unchanged || !adapter.belongs(owner) || !adapter.unchanged(snapshot)) {
                result.reason="native-context-chain-changed";result.priority.clear();return result;
            }
            const auto context=copy(linked->context);
            if(owner!=snapshot.active)result.linked.append(context);
            if(!context.id.isEmpty() && !seen.contains(context.id)) {seen.insert(context.id);result.priority.append(context.id);}
        }
        result.fingerprint=QString::fromLatin1(QCryptographicHash::hash(fingerprint,QCryptographicHash::Sha256).toHex());
        return result;
    }
    Result inspect(const Command &command) const {return select(command).result;}
    Result execute(const Command &command) const {
        if(!onGuiThread())return outcome(Status::Unavailable,"native-command-requires-gui-thread");
        if(*invoking)return outcome(Status::Unavailable,"native-command-reentrant");
        const auto retained=invoking;
        struct Guard {std::shared_ptr<bool> value;~Guard(){*value=false;}} guard{retained};
        *retained=true;
        const auto adapter=port;
        auto selected=select(command);
        if(selected.result.status!=Status::Supported)return selected.result;
        // Filter callbacks may change native focus, enablement or registration.
        // Never use a cached owner after such a callback without revalidation.
        const auto snapshot=selected.snapshot;const auto owner=selected.owner;
        const auto connector=snapshot.find(owner);
        if(connector->filter && (!adapter.filter || !adapter.filter(connector->filter,command.nativeId,owner,snapshot.active)))
            return outcome(Status::Disabled,"native-context-filter-rejected");
        if(!adapter.unchanged(snapshot))return outcome(Status::Unavailable,"native-context-changed-during-filter");
        if(!adapter.enabled(owner,command.nativeId))return outcome(Status::Disabled,"native-action-disabled");
        if(!adapter.unchanged(snapshot))return outcome(Status::Unavailable,"native-context-changed-before-invoke");
        adapter.invoke(owner,command.nativeId);
        return outcome(Status::Invoked,"native-context-action-invoked");
    }
private:
    struct Selection {Result result;Snapshot snapshot;Address owner=0;};
    Port port;
    std::shared_ptr<bool> invoking=std::make_shared<bool>(false);
    static bool onGuiThread() {return qApp && QThread::currentThread()==qApp->thread();}
    static Result outcome(Status status,const QString &reason) {Result result;result.status=status;result.reason=reason;return result;}
    Selection select(const Command &command) const {
        const auto adapter=port;Selection out;
        const auto fail=[&](Status status,const QString &reason){out.result=outcome(status,reason);return out;};
        if(!supports(command))return fail(Status::Unsupported,"native-context-descriptor-unsupported");
        if(!onGuiThread())return fail(Status::Unavailable,"native-command-requires-gui-thread");
        if(!adapter.verified || !adapter.verified())return fail(Status::Unavailable,"native-command-image-unverified");
        if(!adapter.capture || !adapter.unchanged || !adapter.belongs || !adapter.hasAction || !adapter.enabled || !adapter.invoke)
            return fail(Status::Unavailable,"native-context-adapter-unavailable");
        out.snapshot=adapter.capture();
        const auto &snapshot=out.snapshot;
        if(!snapshot.reason.isEmpty())return fail(Status::Unavailable,snapshot.reason);
        const auto native=snapshot.registry.primary.constFind(command.contextA);
        if(native==snapshot.registry.primary.end() || native->id!=command.context.id ||
           (command.contextB!=-1 && snapshot.registry.secondary.value(command.contextB)!=command.context.id))
            return fail(Status::Unsupported,"native-context-identity-mismatch");
        if(!snapshot.active)return fail(Status::Unavailable,"native-active-context-unavailable");
        int matches=0;
        for(const auto &connector:snapshot.connectors) {
            if(connector.context!=command.contextA || !snapshot.contains(connector.address) || !connector.active)continue;
            const bool belongs=adapter.belongs(connector.address);
            if(!adapter.unchanged(snapshot))return fail(Status::Unavailable,"native-context-changed-during-selection");
            if(!belongs)continue;
            const bool exists=adapter.hasAction(connector.address,command.nativeId);
            if(!adapter.unchanged(snapshot))return fail(Status::Unavailable,"native-context-changed-during-selection");
            if(!exists)continue;
            ++matches;out.owner=connector.address;
        }
        if(!adapter.unchanged(snapshot))return fail(Status::Unavailable,"native-context-changed-during-selection");
        if(matches>1)return fail(Status::Ambiguous,"native-context-action-ambiguous");
        if(!matches)return fail(Status::Unavailable,"native-context-action-unavailable");
        if(!adapter.enabled(out.owner,command.nativeId))return fail(Status::Disabled,"native-action-disabled");
        if(!adapter.unchanged(snapshot))return fail(Status::Unavailable,"native-context-changed-during-selection");
        return fail(Status::Supported,"native-context-action-resolved");
    }
    static bool codeVerified() {
        const auto &image=MacNativeImageVerification::supportedImage();if(!image.valid)return false;
        static const bool matches=[&] {
            struct Range {Address address;int size;const char *hash;};
            const Range ranges[]{
                {0x104d53694ULL,1500,"80a0ae2202d4638eff608cd479d3c2bed0bddd911d1321c95fc6d9978d36bb30"},
                {0x100c03560ULL,288,"89027a7e64e37c01efd49ec7556b0d72c96b63e3b875aac47ab781fcc5fd8516"},
                {0x104d3fe80ULL,592,"dfc818c41a54465405ccbd9a642fb9af2db843009629f19223a95d1371dc171b"},
                {0x104d402a8ULL,132,"cb15e6e9aa81200dc822cfb83678d0e4eefc6154e4458120bd816f110b51069e"},
                {0x104d4032cULL,168,"1d1650b0bdf555976511ccdc6282b3636b03b478c32a18167a1f77a4ef6fea64"},
                {0x104d42c84ULL,1488,"8ce3617f18eff84ca1dfaf2beb7bc98e1a980cce6f0aa2f23b92432a2760cde7"}};
            for(const auto &range:ranges) {
                QByteArray bytes(range.size,Qt::Uninitialized);
                if(!MacNativeImageVerification::copyMemory(image.slide+range.address,bytes.data(),bytes.size()) ||
                   QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)return false;
            }
            return true;
        }();
        return matches;
    }
    static bool nativeVirtual(Address object,Address offset,Address &function) {
        Address vtable=0;
        if(!MacNativeImageVerification::copyMemory(object,&vtable,8) || !vtable ||
           !MacNativeImageVerification::copyMemory(vtable+offset,&function,8))return false;
        const auto relative=function-MacNativeImageVerification::supportedImage().slide;
        return relative>=0x10002e000ULL && relative<0x108524c14ULL && relative%4==0;
    }
    static Port nativePort() {
        Port result;
        result.verified=codeVerified;
        result.capture=[] {return MacNativeContextSnapshot::capture(MacNativeImageVerification::copyMemory,
            MacNativeImageVerification::supportedImage().slide);};
        result.unchanged=[](const Snapshot &snapshot){return MacNativeContextSnapshot::unchanged(MacNativeImageVerification::copyMemory,snapshot);};
        result.belongs=[](Address owner) {
            Address method=0;if(!nativeVirtual(owner,0,method))return false;
            return reinterpret_cast<bool (*)(void *)>(MacNativeImageVerification::supportedImage().slide+0x104d3fe80ULL)(reinterpret_cast<void *>(owner));
        };
        result.hasAction=[](Address owner,const QString &id) {
            return reinterpret_cast<bool (*)(void *,const QString &)>(MacNativeImageVerification::supportedImage().slide+0x104d402a8ULL)(reinterpret_cast<void *>(owner),id);
        };
        result.enabled=[](Address owner,const QString &id) {
            return reinterpret_cast<bool (*)(void *,const QString &)>(MacNativeImageVerification::supportedImage().slide+0x104d4032cULL)(reinterpret_cast<void *>(owner),id);
        };
        result.filter=[](Address object,const QString &id,Address owner,Address active) {
            Address function=0;if(!nativeVirtual(object,0x10,function))return false;
            return reinterpret_cast<bool (*)(void *,const QString &,void *,void *)>(function)(
                reinterpret_cast<void *>(object),id,reinterpret_cast<void *>(owner),reinterpret_cast<void *>(active));
        };
        result.invoke=[](Address owner,const QString &id) {
            reinterpret_cast<void (*)(void *,const QString &)>(MacNativeImageVerification::supportedImage().slide+0x104d42c84ULL)(reinterpret_cast<void *>(owner),id);
        };
        return result;
    }
};
}
