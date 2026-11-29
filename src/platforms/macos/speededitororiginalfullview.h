// SPDX-License-Identifier: MIT
#pragma once
#include "speededitoroperationreader.h"
#include "../../core/speededitororiginalcommands.h"
#include <memory>

namespace Unbound::MacSpeedEditorOriginalFullView {
// Reads FULL VIEW's native policy and executes only its resolved original slots.
// The shared recognizer owns timing; this adapter retains no device or UI target.
struct Snapshot {bool valid=false,fullscreen=false;int page=-1;std::uintptr_t edit=0,cut=0;};
using Read=std::function<bool(std::uintptr_t,void *,std::size_t)>;
inline Snapshot readState(const Read &read,std::uintptr_t slide,int page) {
    Snapshot out;out.page=page;if(!read || page<0)return out;
    if(page!=2 && page!=17){out.valid=true;return out;}
    const auto pointer=[&](std::uintptr_t address,std::uintptr_t &value){return read(address,&value,sizeof(value));};
    std::uintptr_t root=0,pages=0,control=0,view=0;
    if(!pointer(slide+0x11df81660ULL,root) || !root || !pointer(root+0x150,pages) || !pages ||
       !pointer(pages+0x78,out.edit) || !pointer(pages+0x60,out.cut))return out;
    const auto target=page==2?out.edit:out.cut;if(!target)return out;
    if(!pointer(target+(page==2?0xe0:0x98),control))return out;
    if(control) {
        int count=0;if(!read(control+4,&count,sizeof(count)))return out;
        if(count) {
            if(!pointer(target+(page==2?0xe8:0xa0),view))return out;
            out.fullscreen=view!=0;
        }
    }
    out.valid=true;return out;
}
inline QString capability() {
#if defined(__aarch64__)
    static const QString status=[] {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return QString::fromLatin1(image.status);
        const struct {std::uintptr_t address;int size;const char *hash;} ranges[]{
            {0x1046b02c0ULL,556,"741005d6500179b2c7076949f4d6ac6418da46ecedf182a560af4653621f65ee"},
            {0x1046c44ecULL,36,"a6626e0e03108554a3fd684ed715d54d79cb8816f1af9e47cc0e319ef8d94bc2"},
            {0x1046c4510ULL,168,"bf6319335be92163d831203e667f05203cead93212cf3ed2ddd0890bb282ee64"},
            {0x10469c964ULL,1868,"4c73e1f3da5820111be5222b6fd528aec8ff6dcec41c1c4f51c1da7875d2a330"},
            {0x102e3d4acULL,12,"478e2f723d47eb7c76f17d8236966ad2aa4004d52dba34604d3ad7e25bd0693c"},
            {0x103b35524ULL,256,"1ca95478a931d64890777cb1c6b113330759cdac8c5ba0a61ef303ae5c2c5aab"},
            {0x102f003c0ULL,28,"9f2cb8854ed0589fe53521fab882020fa315c9e0e41961a9bc426bd6d09e7292"},
            {0x102efac88ULL,24,"8318445c6967457fd97d3e1af9f8c94bb4c27eb8d5bc773b527c5c8d1518fc9c"},
            {0x102efacb8ULL,24,"d13cdbd5ed1d0bb8ace2f47c41838803adabd3297e873c94379d217863e34bd4"},
            {0x102fa2640ULL,24,"1366e45209b9d7209e8deb4a76e47992008e6a871f631e963f543c093b1ba57a"},
            {0x102da7520ULL,40,"be294220f02cd007fb222917e768eee5ee2e43872d93494a68e85479cfc9408d"},
            {0x103b39b34ULL,40,"ede1df77bc7f91da117d34a5312d95a04b77a0bcfb4825cee0133d5aefe6ae97"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(image.slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)
                return QString("native-full-view-code-mismatch");
        }
        return QString();
    }();return status;
#else
    return "unsupported-native-full-view-architecture";
#endif
}
inline Snapshot nativeSnapshot() {
    if(!MacSpeedEditorOperationReader::guiThread() || !capability().isEmpty())return {};
    const auto slide=MacNativeImageVerification::supportedImage().slide;
    const auto page=reinterpret_cast<int (*)()>(slide+0x102f003c0ULL)();
    return readState(MacNativeImageVerification::copyMemory,slide,page);
}
inline QString commandId(bool twice){return twice?"speed-editor.original.full-view.double":"speed-editor.original.full-view.single";}
inline bool handles(const NativeCommandIdentity::Command &command) {
    return command.context.id.isEmpty() && (command.id==commandId(false) || command.id==commandId(true));
}
inline SpeedEditorOriginalCommands::Outcome resolve(const QString &key,const QString &gesture,
        const std::function<QString()> &available=capability,
        const std::function<Snapshot()> &snapshot=nativeSnapshot,
        const std::function<bool()> &sourcePolicy=[] {return false;},const SpeedEditorNativeSource *source=nullptr) {
    using Originals=SpeedEditorOriginalCommands;
    if(key!="full_view" || !available || !available().isEmpty() || !snapshot || !sourcePolicy || !sourcePolicy())return {};
    const auto state=snapshot();if(!state.valid)return {};
    Originals::Outcome out;
    out.policy=SpeedEditorGesturePolicy{true,state.fullscreen?3:1,state.fullscreen,true};out.policy->nativeFamily=true;
    if(source) {
        if(!source->valid)return {};
        if(!source->entered){out.kind=Originals::Kind::NoAction;return out;}
        if(source->logicalKey!=45)return {};
    }
    if(gesture=="press" || gesture=="hold") {
        // Both native SinglePressed/result1 and result3 invoke this exact slot.
        // Gate0 emits on down and again on hold; preserve native policy timing.
        out.kind=Originals::Kind::Command;const auto id=commandId(false);out.command={id,id,{}};return out;
    }
    if(gesture=="double_press") {
        // The recognizer owns reachability. A pending flags3 double remains
        // valid if fullscreen changed; the native slot rechecks that state.
        out.kind=Originals::Kind::Command;const auto id=commandId(true);out.command={id,id,{}};return out;
    }
    return {}; // Native physical held-wheel suppression is a separate source capability.
}
struct Result {bool ok=false;QString reason;};
struct Api {
    std::function<QString()> admission;
    std::function<Snapshot()> snapshot;
    std::function<void(bool)> invoke;
};
inline Api nativeApi() {
    return {capability,nativeSnapshot,[](bool twice) {
        const auto address=MacNativeImageVerification::supportedImage().slide+(twice?0x1046c4510ULL:0x1046c44ecULL);
        // These exact Qt slots ignore slot/receiver/arguments for operation1.
        // Calling the complete entry preserves Edit/Cut/Live native branches.
        reinterpret_cast<void (*)(int,void *,QObject *,void **,bool *)>(address)(1,nullptr,nullptr,nullptr,nullptr);
    }};
}
class Command {
public:
    explicit Command(Api api=nativeApi()):api(std::move(api)) {}
    Result execute(const NativeCommandIdentity::Command &command) const {
        if(!handles(command))return {false,"native-full-view-command-unavailable"};
        if(!MacSpeedEditorOperationReader::guiThread())return {false,"native-full-view-requires-gui-thread"};
        const auto port=api;const auto retained=busy;
        if(*retained)return {false,"native-full-view-reentrant"};
        *retained=true;Guard guard{retained};
        if(!port.admission || !port.snapshot || !port.invoke)return {false,"native-full-view-adapter-unavailable"};
        const auto reason=port.admission();if(!reason.isEmpty())return {false,reason};
        const auto state=port.snapshot();
        if(!state.valid)return {false,"native-full-view-target-unavailable"};
        const bool twice=command.id==commandId(true);
        // The complete double slot can use Cut even when entered from Edit.
        if(twice && (state.page==2 || state.page==17) && !state.cut)return {false,"native-full-view-cut-target-unavailable"};
        try {port.invoke(twice);}catch(...) {return {false,"native-full-view-invocation-failed"};}
        return {true,{}}; // Native reentry may retire targets; never reread or replay.
    }
private:
    Api api;std::shared_ptr<bool> busy=std::make_shared<bool>(false);
    struct Guard {std::shared_ptr<bool> busy;~Guard(){*busy=false;}};
};
}
