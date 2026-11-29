// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativeoperationcode.h"
#include "speededitoroperationreader.h"
#include "nativecompoundidentity.h"
#include "../../core/speededitorjogmotion.h"
#include <cstring>
#include <functional>
#include <memory>

namespace Unbound::MacSpeedEditorNativeOperation {
// Owns one native UI transaction. The caller owns source/profile/context leases
// and relative JOG input routing; this adapter never changes device held state.
enum class Operation { Invalid=-1, TrimIn=0, TrimOut=1, SlipSource=2, SlipDestination=3,
                       Roll=4, TransitionDuration=5, AudioLevel=11, Move=15 };
inline Operation operation(const QString &id) {
    if(id=="speed-editor.native.trim-in")return Operation::TrimIn;
    if(id=="speed-editor.native.trim-out")return Operation::TrimOut;
    if(id=="speed-editor.native.slip-source")return Operation::SlipSource;
    if(id=="speed-editor.native.slip-destination")return Operation::SlipDestination;
    if(id=="speed-editor.native.transition-duration")return Operation::TransitionDuration;
    if(id=="speed-editor.native.roll")return Operation::Roll;
    if(id=="speed-editor.native.audio-level")return Operation::AudioLevel;
    if(id=="speed-editor.native.move")return Operation::Move;
    return Operation::Invalid;
}
inline QString capability() {
#if defined(__aarch64__)
    // This adapter only calls immutable native text. Its source leases exchange
    // DATA pointers, so repeated catalog/wheel admission need not rehash text.
    // A failed verification remains failed for this process, like image identity.
    static const QString status=[] {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return QString::fromLatin1(image.status);
        if(!MacSpeedEditorNativeOperationCode::matches(image.slide))return QString("native-operation-code-mismatch");
        return QString();
    }();
    return status;
#else
    return "unsupported-native-operation-architecture";
#endif
}
inline bool supports(const QString &id) {return operation(id)!=Operation::Invalid && capability().isEmpty();}
struct Result {bool ok=false,active=false;QString reason;};
struct Delta {qint32 integer=0,padding=0;double fraction=0;};
static_assert(sizeof(Delta)==16 && offsetof(Delta,fraction)==8,"Native selector307 delta ABI");
struct Snapshot : MacSpeedEditorOperationReader::Snapshot {
    int currentPage=-1;
    std::uintptr_t player=0,auxiliary=0,trimEditor=0,nested=0,compound=0;
    bool cutRestoreRequired=false;
    std::uintptr_t cutRestoreTarget=0;
};
// The injected port exercises the production lifecycle with real QObject
// lifetime in fixtures. Production uses only the guarded native entries below.
struct Api {
    std::function<QString()> admission;
    std::function<Snapshot()> snapshot;
    std::function<void(QPointer<QObject>,Operation)> begin;
    std::function<void(QObject *,const Delta &)> update;
    std::function<void(QObject *)> finish;
    std::function<std::shared_ptr<void>(const Snapshot &)> retain;
    // Some native begins inline a page preparation after creating the compound.
    // Session retains that compound before this stage can emit native signals.
    std::function<void(QPointer<QObject>,Operation,const Snapshot &)> prepare={};
};
inline Api nativeApi() {
    Api api;
    api.admission=capability;
    api.snapshot=[] {
        Snapshot out;
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return out;
        static_cast<MacSpeedEditorOperationReader::Snapshot &>(out)=MacSpeedEditorOperationReader::snapshot(image.slide);
        if(!out.valid)return out;
        using MacSpeedEditorOperationReader::read;
        if(!read(out.owner+0xb8,out.player) || !read(out.owner+0x20,out.auxiliary) ||
           !read(out.owner+0x28,out.trimEditor) || !read(out.owner+0x30,out.nested))return Snapshot{};
        if(out.transaction && !read(out.transaction+8,out.compound))return Snapshot{};
        unsigned char restore[3]{};
        if(!read(out.owner+0x5a,restore))return Snapshot{};
        out.cutRestoreRequired=out.page==17 && (restore[0]==1 || restore[2]==1);
        if(out.cutRestoreRequired) {
            // Read the guarded102efacb8 ->102fa2640 getter chain without
            // dereferencing a missing intermediate page container.
            std::uintptr_t root=0,pages=0;
            if(read(image.slide+0x11df81660ULL,root) && root &&
               read(root+0x150,pages) && pages)
                read(pages+0x60,out.cutRestoreTarget);
        }
        out.currentPage=reinterpret_cast<int (*)()>(image.slide+0x102f003c0ULL)();
        return out;
    };
    api.begin=[](QPointer<QObject> owner,Operation selected) {
        const auto slide=MacNativeImageVerification::supportedImage().slide;
        if(selected==Operation::TrimIn || selected==Operation::TrimOut) {
            // The original result3 callbacks pass UI kinds0/1 directly. This
            // body prepares the native Cut/Edit trim target and restoration
            // flags; source-viewer selection is rejected by Session below.
            reinterpret_cast<void (*)(QObject *,int)>(slide+0x1046b7b50ULL)(owner.data(),int(selected));
            return;
        }
        if(selected==Operation::SlipSource || selected==Operation::SlipDestination) {
            // Native wrappers10469e248/10469e61c pass UI kinds2/3. The shared
            // body preserves its Cut exclusion and page-specific preparation.
            reinterpret_cast<void (*)(QObject *,int)>(slide+0x10469e250ULL)(owner.data(),int(selected));
            return;
        }
        if(selected==Operation::Roll) {
            reinterpret_cast<void (*)(QObject *)>(slide+0x10469e800ULL)(owner.data());
            return;
        }
        if(selected==Operation::Move) {
            reinterpret_cast<void (*)(QObject *)>(slide+0x1046acfc8ULL)(owner.data());
            if(!owner)return;
            const auto state=MacSpeedEditorOperationReader::snapshot(slide);
            if(!state.valid || state.owner!=reinterpret_cast<std::uintptr_t>(owner.data()) ||
               state.transaction || !state.targetNonempty)return;
        }
        if(selected==Operation::TransitionDuration &&
           reinterpret_cast<int (*)()>(slide+0x102f003c0ULL)()==17) {
            auto *cut=reinterpret_cast<void *(*)()>(slide+0x102efacb8ULL)();
            if(!cut || reinterpret_cast<bool (*)(void *)>(slide+0x103b34ac8ULL)(cut))return;
            if(!owner)return;
        }
        const char *label=selected==Operation::Move?"Move":
            selected==Operation::TransitionDuration?"Keyboard Transition Duration":"Audio Level";
        const QString internal=QString::fromLatin1(label);
        const QString translated=reinterpret_cast<const QMetaObject *>(slide+0x11d3bc1c0ULL)->tr(label,nullptr,-1);
        using Begin=void (*)(QObject *,int,const QString *,const QString *);
        reinterpret_cast<Begin>(slide+0x10469e9bcULL)(owner.data(),int(selected),&internal,&translated);
        // Audio's physical result3 also requests JOG on the active device. The
        // caller already owns a registration-specific relative-JOG lease; no
        // manager-selected device or native pressed-tree state is changed here.
    };
    api.update=[](QObject *owner,const Delta &delta) {
        const auto slide=MacNativeImageVerification::supportedImage().slide;
        reinterpret_cast<void (*)(QObject *,const Delta *)>(slide+0x10469ed04ULL)(owner,&delta);
    };
    api.finish=[](QObject *owner) {
        const auto slide=MacNativeImageVerification::supportedImage().slide;
        // Native callers use kind0 to end a UI-only operation without sending
        // release through a physical gesture detector (1046a1d8c/1046a1de0).
        reinterpret_cast<void (*)(QObject *,int)>(slide+0x10469c1ecULL)(owner,0);
    };
    api.retain=[](const Snapshot &snapshot) {
        return MacNativeCompoundIdentity::retain(MacNativeImageVerification::supportedImage().slide,snapshot.compound);
    };
    api.prepare=[](QPointer<QObject> owner,Operation selected,const Snapshot &expected) {
        if(selected!=Operation::TransitionDuration)return;
        const auto slide=MacNativeImageVerification::supportedImage().slide;
        const auto stillOwned=[&] {
            if(!owner)return false;
            const auto current=MacSpeedEditorOperationReader::snapshot(slide);
            std::uintptr_t compound=0;
            return current.valid && current.owner==expected.owner && current.transaction==expected.transaction &&
                current.kind==expected.kind && current.page==expected.page && current.transaction &&
                MacSpeedEditorOperationReader::read(current.transaction+8,compound) && compound==expected.compound &&
                reinterpret_cast<int (*)()>(slide+0x102f003c0ULL)()==expected.page;
        };
        if(!stillOwned())throw "native-transition-preparation-interrupted";
        // Exact tail of result3 slot1046c2148. Common begin above already
        // installed kind5, page and restoration flags58/59. The native page
        // helpers select the transition target; no QAction/clip approximation.
        if(expected.page==2) {
            reinterpret_cast<void (*)()>(slide+0x1046c84e0ULL)();
        } else if(expected.page==17) {
            auto *cut=reinterpret_cast<void *(*)()>(slide+0x102efacb8ULL)();
            if(!cut)throw "native-transition-cut-unavailable";
            const unsigned char restore=reinterpret_cast<unsigned char (*)(void *)>(slide+0x103b3dbd8ULL)(cut);
            if(!stillOwned())throw "native-transition-preparation-interrupted";
            std::memcpy(reinterpret_cast<unsigned char *>(owner.data())+0x5a,&restore,sizeof(restore));
            const unsigned char prepared=reinterpret_cast<unsigned char (*)()>(slide+0x103c0b3dcULL)();
            if(!stillOwned())throw "native-transition-preparation-interrupted";
            std::memcpy(reinterpret_cast<unsigned char *>(owner.data())+0x5b,&prepared,sizeof(prepared));
        }
    };
    return api;
}

class Session {
public:
    explicit Session(Api api=nativeApi()):state(std::make_shared<State>(std::move(api))) {}
    ~Session() {finish();}
    Result begin(const QString &id) {return begin(operation(id));}
    Result begin(Operation selected) {
        const auto s=state;
        if(!MacSpeedEditorOperationReader::guiThread())return result(s,false,"native-operation-requires-gui-thread");
        if(s->busy || s->active)return result(s,false,"native-operation-already-active");
        if(selected==Operation::Invalid)return result(s,false,"unsupported-native-operation");
        const auto admitted=s->api.admission();
        if(!admitted.isEmpty())return result(s,false,admitted);
        const auto before=s->api.snapshot();
        if(!before.valid)return result(s,false,"native-keyboard-owner-unavailable");
        if(before.transaction || before.kind!=-1 || before.alternate!=-1 || before.player ||
           before.auxiliary || before.trimEditor || before.nested)
            return result(s,false,"native-operation-owner-busy");
        if(before.currentPage!=2 && before.currentPage!=17)return result(s,false,"native-operation-page-unavailable");
        auto *owner=reinterpret_cast<QObject *>(before.owner);
        if(owner->thread()!=QThread::currentThread())return result(s,false,"native-operation-owner-thread-mismatch");
        s->owner=owner;s->address=before.owner;s->selected=selected;s->fraction=0;
        s->finishRequested=false;
        s->busy=true;
        bool threw=false;
        try {s->api.begin(s->owner,selected);} catch(...) {threw=true;}
        s->busy=false;
        if(!s->owner){clear(s);return result(s,false,"native-operation-owner-retired");}
        const auto after=s->api.snapshot();
        if(!after.valid || after.owner!=s->address) {
            s->active=true;
            return result(s,false,"native-operation-owner-changed-during-begin");
        }
        if(after.transaction && after.kind==int(selected)) {
            s->active=true;s->transaction=after.transaction;s->page=after.page;
            try {s->identity=s->api.retain(after);} catch(...) {threw=true;}
            s->compound=after.compound;
            if(!s->identity) {
                const auto cleaned=finishState(s);
                return result(s,false,cleaned.active?cleaned.reason:"native-operation-compound-identity-unavailable");
            }
            if(threw || after.player || after.page!=before.currentPage || after.currentPage!=before.currentPage) {
                const auto cleaned=finishState(s);
                return result(s,false,cleaned.active?cleaned.reason:"native-operation-begin-interrupted");
            }
            if(s->api.prepare && !s->finishRequested) {
                s->busy=true;
                try {s->api.prepare(s->owner,selected,after);} catch(...) {threw=true;}
                s->busy=false;
                const auto prepared=owned(s);
                if(!prepared.valid)return lost(s);
                if(threw || prepared.player || prepared.currentPage!=s->page) {
                    const auto cleaned=finishState(s);
                    return result(s,false,cleaned.active?cleaned.reason:"native-operation-preparation-interrupted");
                }
            }
            if(s->finishRequested)return finishState(s);
            return result(s,true,{});
        }
        if(after.transaction) {
            // Allocation may have succeeded before a throwing native begin
            // installed its UI kind. Preserve and release that exact compound.
            s->active=true;s->transaction=after.transaction;s->page=after.page;
            if(threw && after.kind==-1) {
                const auto cleaned=finishState(s);
                return result(s,false,cleaned.active?cleaned.reason:"native-operation-begin-exception");
            }
            return result(s,false,"native-operation-begin-state-mismatch");
        }
        clear(s);
        return result(s,false,threw?"native-operation-begin-exception":"native-operation-target-unavailable");
    }
    Result update(qint32 rawUnits,double jogScale) {
        const auto s=state;
        if(!MacSpeedEditorOperationReader::guiThread())return result(s,false,"native-operation-requires-gui-thread");
        if(s->busy)return result(s,false,"native-operation-reentrant-update");
        if(!s->active)return result(s,false,"native-operation-not-active");
        const auto before=owned(s);
        if(!before.valid)return lost(s);
        if(before.currentPage!=s->page || before.player || before.alternate!=-1) {
            const auto cleaned=finishState(s);
            return result(s,false,cleaned.active?cleaned.reason:"native-operation-context-changed");
        }
        const auto movement=SpeedEditorJogMotion::advance(rawUnits,jogScale,s->fraction);
        if(!movement.reason.isEmpty())return result(s,false,movement.reason);
        if(!movement.steps)return result(s,true,{});
        s->busy=true;bool threw=false;
        try {s->api.update(s->owner.data(),Delta{movement.steps,0,0});} catch(...) {threw=true;}
        s->busy=false;
        if(!owned(s).valid)return lost(s);
        if(threw || s->finishRequested) {
            const auto cleaned=finishState(s);
            return threw?result(s,false,cleaned.active?cleaned.reason:"native-operation-update-exception"):cleaned;
        }
        return result(s,true,{});
    }
    Result finish() {return finishState(state);}
    bool pending() const {return state->active;}
private:
    Q_DISABLE_COPY(Session)
    struct State {
        explicit State(Api api):api(std::move(api)) {}
        Api api;QPointer<QObject> owner;
        std::shared_ptr<void> identity;
        std::uintptr_t address=0,transaction=0,compound=0;
        Operation selected=Operation::Invalid;
        int page=-1;double fraction=0;
        bool active=false,busy=false,finishRequested=false;
    };
    std::shared_ptr<State> state;
    static Result result(const std::shared_ptr<State> &s,bool ok,const QString &reason) {return {ok,s->active,reason};}
    static void clear(const std::shared_ptr<State> &s) {
        s->owner.clear();s->address=0;s->transaction=0;s->compound=0;s->selected=Operation::Invalid;
        s->page=-1;s->fraction=0;s->active=false;s->finishRequested=false;
        s->identity.reset();
    }
    static Snapshot owned(const std::shared_ptr<State> &s) {
        if(!s->owner || reinterpret_cast<std::uintptr_t>(s->owner.data())!=s->address)return {};
        const auto current=s->api.snapshot();
        if(!current.valid || current.owner!=s->address || current.transaction!=s->transaction ||
           (s->identity && current.compound!=s->compound) ||
           current.kind!=int(s->selected) || current.page!=s->page)return {};
        return current;
    }
    static Result lost(const std::shared_ptr<State> &s) {
        // Native owns its transaction storage. An ended/replaced/destroyed owner
        // must never receive a delayed custom delta or a release for its successor.
        if(!s->owner) {clear(s);return result(s,false,"native-operation-owner-retired");}
        const auto current=s->api.snapshot();
        if(!current.valid || current.owner!=s->address)
            return result(s,false,"native-operation-owner-unavailable");
        if(!s->transaction && current.transaction) {
            // The first after-begin read was unavailable. It is unsafe to adopt
            // a later transaction without knowing that it was ours.
            return result(s,false,"native-operation-begin-identity-unavailable");
        }
        if(current.transaction==s->transaction && current.transaction &&
           (!s->identity || current.compound==s->compound))
            return result(s,false,"native-operation-state-changed");
        clear(s);return result(s,false,"native-operation-ownership-lost");
    }
    static Result finishState(std::shared_ptr<State> s) {
        if(s->busy) {s->finishRequested=true;return result(s,true,"native-operation-finish-deferred");}
        if(!s->active)return result(s,true,{});
        if(!MacSpeedEditorOperationReader::guiThread())return result(s,false,"native-operation-requires-gui-thread");
        if(!s->owner){clear(s);return result(s,true,"native-operation-owner-retired");}
        const auto before=s->api.snapshot();
        if(!before.valid || before.owner!=s->address || !s->transaction ||
           before.transaction!=s->transaction || (s->identity && before.compound!=s->compound))return lost(s);
        // Native END invokes Cut restoration with no null check when the saved
        // page is Cut and flags5a/5c are set. Keep the same compound pending
        // while that required singleton is absent; do not fake cleanup success.
        if(before.cutRestoreRequired && !before.cutRestoreTarget)
            return result(s,false,"native-operation-cut-restore-target-unavailable");
        s->busy=true;bool threw=false;
        try {s->api.finish(s->owner.data());} catch(...) {threw=true;}
        s->busy=false;
        if(!s->owner){clear(s);return result(s,!threw,threw?"native-operation-end-exception":QString());}
        const auto after=s->api.snapshot();
        if(after.valid && after.owner==s->address && !after.transaction && after.kind==-1) {
            clear(s);return result(s,!threw,threw?"native-operation-end-exception":QString());
        }
        if(after.valid && (after.owner!=s->address || after.transaction!=s->transaction))return lost(s);
        // Keep the exact owned transaction pending so the coordinator can report
        // and retry an incomplete END; never pretend a void native call succeeded.
        return result(s,false,threw?"native-operation-end-exception":"native-operation-end-incomplete");
    }
};
}
