// SPDX-License-Identifier: MIT
#pragma once
#include "speededitornativeoperationcode.h"
#include "speededitoroperationreader.h"
#include "speededitorsourceplayer.h"
#include "nativecompoundidentity.h"
#include "nativeeditcapture.h"
#include "../../core/speededitorjogmotion.h"
#include "../../core/nativecommandactivity.h"
#include <cstring>
#include <functional>
#include <memory>

namespace Unbound::MacSpeedEditorNativeOperation {
// Owns one native UI transaction. The caller owns source/profile/context leases
// and relative JOG input routing; this adapter never changes device held state.
enum class Operation { Invalid=-1, TrimIn=0, TrimOut=1, SlipSource=2, SlipDestination=3,
                       Roll=4, TransitionDuration=5, AudioLevel=11, Slide=14, Move=15, SnapResize=100 };
inline Operation operation(const QString &id) {
    if(id=="speed-editor.native.trim-in")return Operation::TrimIn;
    if(id=="speed-editor.native.trim-out")return Operation::TrimOut;
    if(id=="speed-editor.native.slip-source")return Operation::SlipSource;
    if(id=="speed-editor.native.slip-destination")return Operation::SlipDestination;
    if(id=="speed-editor.native.transition-duration")return Operation::TransitionDuration;
    if(id=="speed-editor.native.roll")return Operation::Roll;
    if(id=="speed-editor.native.slide")return Operation::Slide;
    if(id=="speed-editor.native.audio-level")return Operation::AudioLevel;
    if(id=="speed-editor.native.move")return Operation::Move;
    if(id=="speed-editor.original.snap.resize")return Operation::SnapResize;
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
// Only an explicitly admitted edit may initialize the native keyboard owner.
inline QString ensureOwner() {
    if(!MacSpeedEditorOperationReader::guiThread())return "native-operation-requires-gui-thread";
    const auto status=capability();if(!status.isEmpty())return status;
    const auto &image=MacNativeImageVerification::supportedImage();
    if(MacSpeedEditorOperationReader::initializedOwner(image.slide))return {};
    static const bool getterVerified=[] {
        QByteArray code(128,Qt::Uninitialized);
        const auto &image=MacNativeImageVerification::supportedImage();
        return MacNativeImageVerification::copyMemory(image.slide+0x102bfcda0ULL,code.data(),code.size()) &&
            QCryptographicHash::hash(code,QCryptographicHash::Sha256).toHex()=="8d69aca4e8b2e084de23deffbfcec86d87430a3e12b531f46ff33839fa6baad5";
    }();
    if(!getterVerified)return "Native keyboard edit owner is unavailable.";
    reinterpret_cast<void *(*)()>(image.slide+0x102bfcda0ULL)();
    return MacSpeedEditorOperationReader::initializedOwner(image.slide)?QString():QString("Native keyboard edit owner could not be initialized.");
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
using EditCompletion=NativeEditCapture;
using Capture=std::function<EditCompletion(Operation,const Snapshot &)>;
inline Capture &editCapture() {
    static Capture capture;
    return capture;
}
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
    std::function<MacSpeedEditorSourcePlayer::Observation(int)> sourcePlayer={};
    std::function<bool(const MacSpeedEditorSourcePlayer::Observation &)> sourcePlayerStillOwnsModel={};
    Capture captureEdit={};
    std::function<void()> editCompleted={};
};
inline Api nativeApi() {
    Api api;
    api.admission=capability;
    api.captureEdit=[](Operation operation,const Snapshot &state){
        const auto &capture=editCapture();
        return capture?capture(operation,state):EditCompletion{};
    };
    api.editCompleted=[]{
        if(auto *activity=NativeCommandActivity::existing())activity->completed("native-operation");
    };
    api.sourcePlayer=MacSpeedEditorSourcePlayer::current;
    api.sourcePlayerStillOwnsModel=MacSpeedEditorSourcePlayer::stillOwnsModel;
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
        if(selected==Operation::SnapResize) {
            reinterpret_cast<void (*)(QObject *,int)>(slide+0x1046b00f8ULL)(owner.data(),3);
            return;
        }
        if(selected==Operation::TrimIn || selected==Operation::TrimOut) {
            // The original result3 callbacks pass UI kinds0/1 directly. This
            // body prepares the native Cut/Edit trim target and restoration
            // flags; source-viewer selection is rejected by Session below.
            reinterpret_cast<void (*)(QObject *,int)>(slide+0x1046b7b50ULL)(owner.data(),int(selected));
            return;
        }
        if(selected==Operation::SlipSource || selected==Operation::SlipDestination || selected==Operation::Slide) {
            // Native wrappers10469e248/10469e61c pass UI kinds2/3. The shared
            // body also receives kind14 from ROLL's result4 slot1046c20b8.
            // It preserves the distinct Slide compound, Cut exclusion and
            // page-specific preparation. Source eligibility belongs to routing.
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
        // Native Audio's quiet Jog is committed through the source-aware
        // before-BEGIN port. Assigned custom commands keep their own hardware
        // custody; this GUI edit adapter does not select a physical device.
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
    // Source preparation may commit a Native effect, but it does not own the
    // edit transaction. Session supplies the exact idle-owner revalidation.
    // A compound-less alternate needs an external ownership receipt. The
    // caller must be able to distinguish a successor with identical fields.
    using Ownership=std::function<bool()>;
    using BeforeBegin=std::function<Result(const std::function<bool()> &)>;
    explicit Session(Api api=nativeApi()):state(std::make_shared<State>(std::move(api))) {}
    ~Session() {finish();}
    Result begin(const QString &id,const BeforeBegin &prepare={}) {return begin(operation(id),prepare);}
    Result begin(Operation selected,const BeforeBegin &prepare={},Ownership alternateOwner={}) {
        const auto s=state;
        if(!MacSpeedEditorOperationReader::guiThread())return result(s,false,"native-operation-requires-gui-thread");
        if(s->busy || s->active)return result(s,false,"native-operation-already-active");
        if(selected==Operation::Invalid)return result(s,false,"unsupported-native-operation");
        if(selected==Operation::SnapResize && (!alternateOwner || !alternateOwner()))
            return result(s,false,"native-snap-resize-ownership-unavailable");
        const auto admitted=s->api.admission();
        if(!admitted.isEmpty())return result(s,false,admitted);
        const auto before=s->api.snapshot();
        if(!before.valid)return result(s,false,"native-keyboard-owner-unavailable");
        if(!idle(before))
            return result(s,false,"native-operation-owner-busy");
        if(before.currentPage!=2 && before.currentPage!=17)return result(s,false,"native-operation-page-unavailable");
        auto *owner=reinterpret_cast<QObject *>(before.owner);
        if(owner->thread()!=QThread::currentThread())return result(s,false,"native-operation-owner-thread-mismatch");
        s->owner=owner;s->address=before.owner;s->selected=selected;s->fraction=0;
        s->finishRequested=false;
        s->alternateOwner=std::move(alternateOwner);
        s->busy=true;
        if(prepare) {
            const auto eligible=[s,before] {
                if(s->finishRequested || !s->owner)return false;
                const auto current=s->api.snapshot();
                return s->owner && !s->finishRequested && current.valid && current.owner==before.owner &&
                    current.currentPage==before.currentPage && idle(current);
            };
            Result prepared;
            try {prepared=prepare(eligible);}catch(...) {prepared={false,false,"native-operation-source-preparation-exception"};}
            bool current=false;
            try {current=eligible();}catch(...) {}
            s->busy=false;
            if(!prepared.ok || !current) {
                // The source effect can already be committed. Never roll it
                // back, begin against a successor, or end somebody else's edit.
                clear(s);return result(s,false,prepared.ok?QStringLiteral("native-operation-source-preparation-retired"):prepared.reason);
            }
            s->busy=true;
        }
        if(s->alternateOwner && !s->alternateOwner()) {
            s->busy=false;
            clear(s);
            return result(s,false,"native-snap-resize-ownership-lost");
        }
        if(before.currentPage==2 && (selected==Operation::TrimIn || selected==Operation::TrimOut) && s->api.sourcePlayer) {
            try {s->sourcePlayer=s->api.sourcePlayer(before.currentPage);}catch(...) {}
            if(!s->sourcePlayer.valid || !s->owner || s->finishRequested) {
                s->busy=false;clear(s);
                return result(s,false,"native-operation-source-player-unavailable");
            }
        }
        bool threw=false;
        try {s->api.begin(s->owner,selected);} catch(...) {threw=true;}
        s->busy=false;
        if(!s->owner){clear(s);return result(s,false,"native-operation-owner-retired");}
        const auto after=s->api.snapshot();
        if(!after.valid || after.owner!=s->address) {
            s->active=true;
            return result(s,false,"native-operation-owner-changed-during-begin");
        }
        if(selected==Operation::SnapResize) {
            s->page=before.currentPage;
            if(!snapResize(after,s->page) || !s->alternateOwner()) {
                clear(s);
                return result(s,false,"native-snap-resize-begin-unverified");
            }
            s->active=true;
            if(threw || s->finishRequested || after.currentPage!=s->page) {
                const auto ended=finishState(s);
                return threw?result(s,false,"native-snap-resize-begin-interrupted"):ended;
            }
            return result(s,true,{});
        }
        if(after.transaction && after.kind==int(selected)) {
            s->active=true;s->transaction=after.transaction;s->page=after.page;s->savedPlayer=after.player;
            try {s->identity=s->api.retain(after);} catch(...) {threw=true;}
            s->compound=after.compound;
            if(!s->identity) {
                const auto cleaned=finishState(s);
                return result(s,false,cleaned.active?cleaned.reason:"native-operation-compound-identity-unavailable");
            }
            if(threw || (after.player && s->sourcePlayer.address()!=after.player) ||
               after.page!=before.currentPage || after.currentPage!=before.currentPage) {
                const auto cleaned=finishState(s);
                return result(s,false,cleaned.active?cleaned.reason:"native-operation-begin-interrupted");
            }
            if(s->api.prepare && !s->finishRequested) {
                s->busy=true;
                try {s->api.prepare(s->owner,selected,after);} catch(...) {threw=true;}
                s->busy=false;
                const auto prepared=owned(s);
                if(!prepared.valid)return lost(s);
                if(threw || prepared.player!=s->savedPlayer || prepared.currentPage!=s->page) {
                    const auto cleaned=finishState(s);
                    return result(s,false,cleaned.active?cleaned.reason:"native-operation-preparation-interrupted");
                }
            }
            if(s->finishRequested)return finishState(s);
            if(s->api.captureEdit && selected!=Operation::AudioLevel && selected!=Operation::TransitionDuration &&
               after.page==2) {
                s->busy=true;
                try {s->completeEdit=s->api.captureEdit(selected,after);} catch(...) {threw=true;}
                s->busy=false;
                if(threw || s->finishRequested) {
                    const auto cleaned=finishState(s);
                    return result(s,false,cleaned.active?cleaned.reason:"native-operation-edit-capture-interrupted");
                }
            }
            return result(s,true,{});
        }
        if(after.transaction) {
            // Allocation may have succeeded before a throwing native begin
            // installed its UI kind. Preserve and release that exact compound.
            s->active=true;s->transaction=after.transaction;s->page=after.page;s->savedPlayer=after.player;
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
        if(before.currentPage!=s->page || before.player!=s->savedPlayer || (s->selected!=Operation::SnapResize && before.alternate!=-1)) {
            const auto cleaned=finishState(s);
            return result(s,false,cleaned.active?cleaned.reason:"native-operation-context-changed");
        }
        if(before.player) {
            const auto current=observeSourcePlayer(s,before.currentPage);
            if(!current.valid)return result(s,false,"native-operation-source-player-unavailable");
            if(current.address()!=before.player)return result(s,true,{});
            if(!sameSourcePlayer(s,current))return result(s,false,"native-operation-source-player-replaced");
        }
        const auto movement=SpeedEditorJogMotion::advance(rawUnits,jogScale,s->fraction);
        if(!movement.reason.isEmpty())return result(s,false,movement.reason);
        if(!movement.steps)return result(s,true,{});
        s->busy=true;bool threw=false;
        try {s->api.update(s->owner.data(),Delta{movement.steps,0,0});} catch(...) {threw=true;}
        if(!threw && !s->finishRequested && s->completeEdit.step && owned(s).valid) {
            try {s->completeEdit.step(movement.steps);} catch(...) {threw=true;}
        }
        s->busy=false;
        if(!owned(s).valid)return lost(s);
        if(threw || s->finishRequested) {
            const auto cleaned=finishState(s);
            return threw?result(s,false,cleaned.active?cleaned.reason:"native-operation-update-exception"):cleaned;
        }
        return result(s,true,{});
    }
    // Observe a native semantic action which may itself END the current
    // transaction. Never finish first, adopt a successor, or restart this hold.
    Result reconcileNativeState() {
        const auto s=state;
        if(!MacSpeedEditorOperationReader::guiThread())return result(s,false,"native-operation-requires-gui-thread");
        if(s->busy)return result(s,false,"native-operation-reentrant-reconciliation");
        if(!s->active)return result(s,true,{});
        if(!s->owner){clear(s);return result(s,true,"native-operation-owner-retired");}
        Snapshot current;
        try {current=s->api.snapshot();}catch(...) {return result(s,false,"native-operation-observation-failed");}
        if(!s->owner){clear(s);return result(s,true,"native-operation-owner-retired");}
        if(!current.valid || current.owner!=s->address)return lost(s,current);
        if(s->selected==Operation::SnapResize) {
            if(snapResize(current,s->page) && s->alternateOwner())return result(s,true,{});
            return lost(s,current);
        }
        if(!current.transaction) {
            // A partially torn-down owner is not proof that all native END
            // work finished. Keep its retained compound until a later read.
            if(current.kind!=-1 || current.page!=-1 || current.alternate!=-1 ||
               current.player || current.auxiliary || current.trimEditor || current.nested)
                return result(s,false,"native-operation-end-incomplete");
            clear(s);return result(s,true,{});
        }
        if(current.transaction!=s->transaction)return lost(s,current);
        // The same native scope with its compound temporarily cleared is a
        // partial END, not an identified successor whose lifetime we can ignore.
        if(!current.compound)return result(s,false,"native-operation-end-incomplete");
        if(s->identity && current.compound!=s->compound)return lost(s,current);
        if(!s->identity || current.kind!=int(s->selected) || current.page!=s->page ||
           current.alternate!=-1 || current.currentPage!=s->page || current.player!=s->savedPlayer)
            return result(s,false,"native-operation-state-changed");
        if(current.player) {
            const auto player=observeSourcePlayer(s,current.currentPage);
            if(!player.valid || (player.address()==current.player && !sameSourcePlayer(s,player)))
                return result(s,false,"native-operation-source-player-unavailable");
        }
        return result(s,true,{});
    }
    Result finish() {return finishState(state);}
    bool pending() const {return state->active;}
    Operation currentOperation() const {return pending()?state->selected:Operation::Invalid;}
private:
    static bool idle(const Snapshot &snapshot) {
        return !snapshot.transaction && snapshot.kind==-1 && snapshot.alternate==-1 && !snapshot.player &&
            !snapshot.auxiliary && !snapshot.trimEditor && !snapshot.nested;
    }
    static bool snapResize(const Snapshot &snapshot,int page) {
        return snapshot.valid && !snapshot.transaction && snapshot.kind==-1 &&
            snapshot.alternate==3 && snapshot.page==page && !snapshot.player &&
            !snapshot.auxiliary && !snapshot.trimEditor && !snapshot.nested;
    }
    Q_DISABLE_COPY(Session)
    struct State {
        explicit State(Api api):api(std::move(api)) {}
        Api api;QPointer<QObject> owner;
        std::shared_ptr<void> identity;
        Ownership alternateOwner;
        EditCompletion completeEdit;
        bool metadataFailed=false;
        MacSpeedEditorSourcePlayer::Observation sourcePlayer;
        std::uintptr_t savedPlayer=0;
        std::uintptr_t address=0,transaction=0,compound=0;
        Operation selected=Operation::Invalid;
        int page=-1;double fraction=0;
        bool active=false,busy=false,finishRequested=false;
    };
    std::shared_ptr<State> state;
    static Result result(const std::shared_ptr<State> &s,bool ok,const QString &reason) {return {ok,s->active,reason};}
    static MacSpeedEditorSourcePlayer::Observation observeSourcePlayer(const std::shared_ptr<State> &s,int page) {
        if(!s->api.sourcePlayer)return {};
        try {return s->api.sourcePlayer(page);}catch(...) {return {};}
    }
    static bool sameSourcePlayer(const std::shared_ptr<State> &s,const MacSpeedEditorSourcePlayer::Observation &current) {
        return current.object && s->sourcePlayer.object && current.object==s->sourcePlayer.object &&
            current.model && current.model==s->sourcePlayer.model;
    }
    static void clear(const std::shared_ptr<State> &s) {
        s->owner.clear();s->address=0;s->transaction=0;s->compound=0;s->selected=Operation::Invalid;
        s->page=-1;s->fraction=0;s->active=false;s->finishRequested=false;
        s->identity.reset();
        s->alternateOwner={};
        clearPreview(s);
        s->completeEdit={};s->metadataFailed=false;
        s->sourcePlayer={};s->savedPlayer=0;
    }
    static void clearPreview(const std::shared_ptr<State> &s) {
        s->completeEdit.step={};
        if(auto clear=std::exchange(s->completeEdit.clear,{}))clear();
    }
    static Snapshot owned(const std::shared_ptr<State> &s) {
        if(!s->owner || reinterpret_cast<std::uintptr_t>(s->owner.data())!=s->address)return {};
        const auto current=s->api.snapshot();
        if(s->selected==Operation::SnapResize)
            return current.owner==s->address && snapResize(current,s->page) && s->alternateOwner()?current:Snapshot{};
        if(!current.valid || current.owner!=s->address || current.transaction!=s->transaction ||
           (s->identity && current.compound!=s->compound) ||
           current.kind!=int(s->selected) || current.page!=s->page)return {};
        return current;
    }
    static Result lost(const std::shared_ptr<State> &s) {
        if(!s->owner) {clear(s);return result(s,false,"native-operation-owner-retired");}
        return lost(s,s->api.snapshot());
    }
    static Result lost(const std::shared_ptr<State> &s,const Snapshot &current) {
        // Native owns its transaction storage. An ended/replaced/destroyed owner
        // must never receive a delayed custom delta or a release for its successor.
        if(!s->owner) {clear(s);return result(s,false,"native-operation-owner-retired");}
        if(!current.valid || current.owner!=s->address)
            return result(s,false,"native-operation-owner-unavailable");
        if(s->selected==Operation::SnapResize) {
            clear(s);
            return result(s,false,"native-snap-resize-ownership-lost");
        }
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
        if(!before.valid || before.owner!=s->address)return lost(s,before);
        if(s->selected==Operation::SnapResize) {
            if(!snapResize(before,s->page) || !s->alternateOwner())return lost(s,before);
        } else if(!s->transaction || before.transaction!=s->transaction ||
                  (s->identity && before.compound!=s->compound))return lost(s,before);
        if(before.player!=s->savedPlayer)return result(s,false,"native-operation-source-player-state-changed");
        if(before.player) {
            // END compares raw addresses. If the current source has reused the
            // address, defer instead of restoring a successor's saved mode.
            const auto current=observeSourcePlayer(s,before.currentPage);
            bool safe=current.valid && (current.address()!=before.player || sameSourcePlayer(s,current));
            if(!current.valid && s->sourcePlayer.address()==before.player && s->api.sourcePlayerStillOwnsModel) {
                // On leaving Edit, the saved current-player getter may have
                // another page's ABI. A surviving original object/model still
                // excludes a same-address successor at this call boundary.
                try {safe=s->api.sourcePlayerStillOwnsModel(s->sourcePlayer);}catch(...) {}
            }
            if(!safe)return result(s,false,"native-operation-source-player-cleanup-pending");
        }
        // Native END invokes Cut restoration with no null check when the saved
        // page is Cut and flags5a/5c are set. Keep the same compound pending
        // while that required singleton is absent; do not fake cleanup success.
        if(before.cutRestoreRequired && !before.cutRestoreTarget)
            return result(s,false,"native-operation-cut-restore-target-unavailable");
        s->busy=true;bool threw=false;
        clearPreview(s);
        if(auto complete=std::exchange(s->completeEdit.commit,{})) {
            try {s->metadataFailed=!complete();} catch(...) {s->metadataFailed=true;}
            if(!owned(s).valid){s->busy=false;return lost(s);}
        }
        try {s->api.finish(s->owner.data());} catch(...) {threw=true;}
        s->busy=false;
        if(!s->owner){clear(s);return result(s,!threw,threw?"native-operation-end-exception":QString());}
        const auto after=s->api.snapshot();
        if(after.valid && after.owner==s->address && !after.transaction && after.kind==-1 && after.alternate==-1 && !after.player) {
            const bool failed=s->metadataFailed;
            const bool edited=s->selected!=Operation::AudioLevel;
            clear(s);
            if(edited && s->api.editCompleted)s->api.editCompleted();
            if(failed)return result(s,false,"native-operation-marker-history-failed");
            return result(s,!threw,threw?"native-operation-end-exception":QString());
        }
        if(after.valid && (after.owner!=s->address || after.transaction!=s->transaction))return lost(s);
        // Keep the exact owned transaction pending so the coordinator can report
        // and retry an incomplete END; never pretend a void native call succeeded.
        return result(s,false,threw?"native-operation-end-exception":"native-operation-end-incomplete");
    }
};
}
