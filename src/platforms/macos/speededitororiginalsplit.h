// SPDX-License-Identifier: MIT
#pragma once
#include "speededitoroperationreader.h"
#include "speededitornativeoperation.h"
#include "../../core/speededitororiginalcommands.h"
#include <functional>
#include <memory>

namespace Unbound::MacSpeedEditorOriginalSplit {
// Executes one already-resolved original SPLIT tap through its real native
// target-selection body. Source/context arbitration and MOVE transactions belong
// to the existing runtime and operation Session, respectively.
struct Result {bool ok=false;QString reason;};
struct Snapshot {
    QPointer<QObject> owner,detector;
    std::uintptr_t target=0;
    int page=-1,state=-1,result=-1,timer=0,flags=0;
    bool valid=false,idle=false,gate=false;
};
struct Api {
    std::function<QString()> admission;
    std::function<Snapshot()> snapshot;
    std::function<void(QObject *,bool)> edge;
    std::function<void(QObject *)> cancel;
    std::function<Snapshot(QPointer<QObject>)> readDetector;
};
inline QString capability() {
#if defined(__aarch64__)
    static const QString status=[] {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return QString::fromLatin1(image.status);
        const struct {std::uintptr_t address;int size;const char *hash;} ranges[]{
            {0x1046a9f80ULL,360,"b471e5e147d96e0a10b0470968bf8ecc476de7e179abae95ab6a01f32e13ce1b"},
            {0x1046c2bc4ULL,2312,"b885ae2b7dba75010cfc37594fa0f50584208dfcee1d51e2a8661c31f75273dc"},
            {0x1058a9cdcULL,96,"fa0f34642641448f8f9a52cff9c904231ca351f2ace20932987e6bf2452c2939"},
            {0x1058a9e5cULL,1304,"98196ca46bb0817aed1751b0ed1b48482063c0d45e5d1379c4408b2f19ff7273"},
            {0x1058aa374ULL,544,"86ac1f33e02eb0c3ffa325aee6d3c648216742689739f0df8f44483095501fd8"},
            {0x1058aaa7cULL,100,"b4e263292715d4a7fcee7ca4e78fadf9b35d76076f0ad56841d66c8015016166"},
            {0x102f003c0ULL,28,"9f2cb8854ed0589fe53521fab882020fa315c9e0e41961a9bc426bd6d09e7292"},
            {0x105770ae0ULL,196,"89b62dec16c0cbd1255bcea8f718cad6501fa53b6ad4dfd92c7bd7fcafec74b4"},
            {0x103ccbe20ULL,36,"aa48610a1d6f2e481d36e87b699293a71d8024cfa6e3f45efe88ef89091bde47"}
        };
        for(const auto &range:ranges) {
            QByteArray bytes(range.size,Qt::Uninitialized);
            if(!MacNativeImageVerification::copyMemory(image.slide+range.address,bytes.data(),bytes.size()) ||
               QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=range.hash)
                return QString("native-split-code-mismatch");
        }
        return QString();
    }();
    return status;
#else
    return "unsupported-native-split-architecture";
#endif
}
inline SpeedEditorOriginalCommands::Outcome resolve(const QString &key,const QString &gesture,
        const std::function<QString()> &singleCapability=capability,
        const std::function<bool(const QString &)> &continuousCapability=MacSpeedEditorNativeOperation::supports,
        const std::function<bool()> &sourceProtocolCapability=[] {return false;}) {
    using Originals=SpeedEditorOriginalCommands;
    if(key!="split" || !singleCapability || !singleCapability().isEmpty())return {};
    // Native flags1 repeats singles; it has no separate double/double-hold.
    // A custom double enables arbitration in the shared router by user choice.
    if(gesture=="double_press")return {Originals::Kind::NoAction,{},false};
    // Original raw47 also stops playback and selects persistent JOG. The
    // temporary custom wheel override is not that source protocol. Until its
    // outcome-dependent effects are implemented, do not admit these native
    // gestures merely because their GUI action bodies are available.
    if(!sourceProtocolCapability || !sourceProtocolCapability())return {};
    if(gesture=="press")return {Originals::Kind::Command,
        {"speed-editor.original.split.press","speed-editor.original.split.press",{}},false,false,true};
    if((gesture=="hold" || gesture=="hold_left" || gesture=="hold_right") &&
       continuousCapability && continuousCapability("speed-editor.native.move"))
        return {Originals::Kind::Command,{"speed-editor.native.move","speed-editor.native.move",{}},false,true,true};
    return {};
}
inline Snapshot nativeDetector(std::uintptr_t detector) {
    Snapshot out;
    if(!detector || !MacSpeedEditorOperationReader::guiThread())return out;
    const auto &image=MacNativeImageVerification::supportedImage();
    if(!image.valid)return out;
    using MacSpeedEditorOperationReader::read;
    std::uintptr_t vptr=0;unsigned char gate=0;
    if(!read(detector,vptr) || vptr!=image.slide+0x11d4df648ULL ||
       !read(detector+0x10,gate) || !read(detector+0x14,out.state) ||
       !read(detector+0x18,out.flags) || !read(detector+0x1c,out.timer) ||
       !read(detector+0x20,out.result))return {};
    auto *object=reinterpret_cast<QObject *>(detector);
    if(object->thread()!=QThread::currentThread())return {};
    out.detector=object;out.gate=gate==1;out.valid=true;return out;
}
inline Api nativeApi() {
    Api api;api.admission=capability;
    api.snapshot=[] {
        Snapshot out;
        if(!MacSpeedEditorOperationReader::guiThread())return out;
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return out;
        using MacSpeedEditorOperationReader::read;
        const auto native=MacSpeedEditorOperationReader::snapshot(image.slide);
        if(!native.valid)return out;
        auto *owner=reinterpret_cast<QObject *>(native.owner);
        if(owner->thread()!=QThread::currentThread())return out;
        out.owner=owner;
        std::uintptr_t detector=0,player=0,auxiliary=0,trim=0,nested=0;
        if(!read(native.owner+0x290,detector) || !read(native.owner+0xb8,player) ||
           !read(native.owner+0x20,auxiliary) || !read(native.owner+0x28,trim) ||
           !read(native.owner+0x30,nested))return Snapshot{};
        out.idle=!native.transaction && native.kind==-1 && native.alternate==-1 &&
            native.activeValue==-1 && !player && !auxiliary && !trim && !nested;
        if(detector) {
            const auto state=nativeDetector(detector);
            if(!state.valid)return out;
            out.detector=state.detector;out.gate=state.gate;out.flags=state.flags;
            out.state=state.state;out.result=state.result;out.timer=state.timer;
        }
        out.page=reinterpret_cast<int (*)()>(image.slide+0x102f003c0ULL)();
        // SPLIT's action body dereferences these current Edit/Cut targets. Use
        // the native getters and reject absence before entering that body.
        std::uintptr_t holder=0,service=0,session=0;unsigned char ready=0;
        if(!read(image.slide+0x11d2b3088ULL,holder) || !read(holder,ready) || !(ready&1) ||
           !read(holder+8,service) || !service || !read(service+0x48,session) || !session)return out;
        out.target=session;
        if(out.page==2) {
            out.target=reinterpret_cast<std::uintptr_t (*)(void *)>(image.slide+0x105770ae0ULL)(reinterpret_cast<void *>(session));
            if(!out.target)return out;
        } else if(out.page==17) {
            const auto timeline=reinterpret_cast<std::uintptr_t (*)()>(image.slide+0x103ccbe20ULL)();
            if(!timeline || !read(timeline+8,out.target) || !out.target)return out;
        }
        out.valid=true;return out;
    };
    api.edge=[](QObject *owner,bool pressed) {
        const auto slide=MacNativeImageVerification::supportedImage().slide;
        reinterpret_cast<void (*)(QObject *,bool)>(slide+0x1046a9f80ULL)(owner,pressed);
    };
    api.cancel=[](QObject *detector) {
        const auto slide=MacNativeImageVerification::supportedImage().slide;
        // For flags1 this native reset kills its timer and resets state without
        // emitting SinglePressed. For flags3 it can emit; only flags1 is admitted.
        reinterpret_cast<void (*)(QObject *)>(slide+0x1058aaa7cULL)(detector);
    };
    api.readDetector=[](QPointer<QObject> detector) {
        return detector?nativeDetector(reinterpret_cast<std::uintptr_t>(detector.data())):Snapshot{};
    };
    return api;
}
class Command {
public:
    explicit Command(Api api=nativeApi()):api(std::move(api)) {}
    Result execute() const {
        if(!MacSpeedEditorOperationReader::guiThread())return {false,"native-split-requires-gui-thread"};
        const auto port=api;const auto retained=busy;
        if(*retained)return {false,"native-split-reentrant"};
        *retained=true;Guard guard{retained};
        if(!port.admission || !port.snapshot || !port.edge || !port.cancel || !port.readDetector)
            return {false,"native-split-adapter-unavailable"};
        const auto reason=port.admission();if(!reason.isEmpty())return {false,reason};
        const auto before=port.snapshot();
        if(!before.valid || !before.owner || !before.idle)return {false,"native-split-owner-unavailable"};
        if(before.detector && !settled(before))return {false,"native-split-detector-busy"};
        if(before.owner->thread()!=QThread::currentThread())return {false,"native-split-owner-thread-mismatch"};
        bool threw=false;
        // This is a synchronous resolved semantic action, not replayed HID
        // input: flags1/gate1 down has no action; release cancels the timer
        // before invoking the native target-dependent split slot exactly once.
        try {port.edge(before.owner.data(),true);}catch(...) {threw=true;}
        if(!before.owner) {
            cancel(port,before.detector);
            return {false,"native-split-owner-retired"};
        }
        const auto pending=port.snapshot();
        if(!sameOwner(before,pending) || !pending.detector || !flags(pending) ||
           (before.detector && before.detector!=pending.detector)) {
            cancel(port,before.detector);
            return {false,"native-split-detector-changed"};
        }
        if(threw || !pending.valid || !pending.idle || pending.page!=before.page || pending.target!=before.target ||
           pending.state!=0 || pending.result!=0 || pending.timer<=0) {
            const auto canceled=cancel(port,pending.detector);
            return {false,canceled?"native-split-interrupted":"native-split-cancel-incomplete"};
        }
        try {port.edge(before.owner.data(),false);}catch(...) {threw=true;}
        if(!before.owner) {
            cancel(port,pending.detector);
            return {false,"native-split-owner-retired"};
        }
        const auto after=port.snapshot();
        if(!sameOwner(pending,after) || after.detector!=pending.detector) {
            cancel(port,pending.detector);
            return {false,"native-split-detector-changed"};
        }
        if(!settled(after) || after.result!=1) {
            cancel(port,pending.detector);
            return {false,"native-split-incomplete"};
        }
        return {!threw,threw?QString("native-split-invocation-failed"):QString()};
    }
private:
    Api api;std::shared_ptr<bool> busy=std::make_shared<bool>(false);
    struct Guard {std::shared_ptr<bool> busy;~Guard(){*busy=false;}};
    static bool flags(const Snapshot &s) {return s.flags==1 && s.gate;}
    static bool settled(const Snapshot &s) {return flags(s) && s.timer<=0 && (s.state==-1 || s.state==1);}
    static bool sameOwner(const Snapshot &a,const Snapshot &b) {return a.owner && a.owner==b.owner;}
    static bool cancel(const Api &api,QPointer<QObject> detector) {
        if(!detector)return true; // Destruction removes this detector's Qt timer.
        const auto current=api.readDetector(detector);
        if(!current.valid || current.detector!=detector || !flags(current))return false;
        if(current.timer<=0)return true;
        try {api.cancel(detector.data());}catch(...) {return false;}
        if(!detector)return true;
        const auto after=api.readDetector(detector);
        return after.valid && after.detector==detector && after.timer<=0 && after.state==-1;
    }
};
}
