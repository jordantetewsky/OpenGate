// SPDX-License-Identifier: MIT
#pragma once
#include "speededitoroperationreader.h"
#include "../../core/speededitororiginalcommands.h"
#include "../../core/speededitornativesource.h"
#include <array>
#include <memory>

namespace Unbound::MacSpeedEditorOriginalDirect {
// Executes resolved original actions whose native physical entry has no gesture
// detector. It owns no input, timing, mode, transaction or saved assignment state.
struct Body {
    const char *key;
    std::uint16_t rawKey;
    std::uintptr_t address;
    int size;
    const char *hash;
};
inline constexpr std::array<Body,6> bodies{{
    {"cut",15,0x1046b70b8ULL,188,"1540e905f4d0ea30b466e49c883dc0c0a876c100131065b07c66e77871176581"},
    {"dis",16,0x1046b7174ULL,188,"27dd98e998a21a99aa3a0d999579b023646173a544af5b91e09858cb59dedaad"},
    {"smth_cut",17,0x1046b7230ULL,184,"4ea5e1e59ebd85619d381884e0fc0aa5e0b5d34c531ebd069c15a9586f27fa6f"},
    {"ripl_del",43,0x1046b0290ULL,48,"ce2244e5fa27fb07d569dfd5ed0e19308476c1e1c9c2e49dd86d92436831d955"},
    {"sync_bin",31,0x1046afea4ULL,16,"28f508542717315ffcc01a7b11ffc998bb4decb2b6bd675a85ee0b54fb418bbb"},
    {"stop_play",60,0x1046b9588ULL,92,"516c6355d2a39b7a08a6a29795ad2cdae03c0236b322180806c4c3485ebbc5af"}
}};
inline const Body *body(const QString &key) {
    for(const auto &entry:bodies)if(key==QLatin1String(entry.key))return &entry;
    return nullptr;
}
inline QString commandId(const Body &entry) {return "speed-editor.original.direct."+QString::fromLatin1(entry.key);}
inline const Body *bodyForCommand(const NativeCommandIdentity::Command &command) {
    if(!command.context.id.isEmpty())return nullptr;
    for(const auto &entry:bodies)if(command.id==commandId(entry))return &entry;
    return nullptr;
}
inline QString capability() {
#if defined(__aarch64__)
    static const QString status=[] {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid)return QString::fromLatin1(image.status);
        const auto matches=[&](std::uintptr_t address,int size,const char *hash) {
            QByteArray bytes(size,Qt::Uninitialized);
            return MacNativeImageVerification::copyMemory(image.slide+address,bytes.data(),bytes.size()) &&
                QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()==hash;
        };
        for(const auto &entry:bodies)if(!matches(entry.address,entry.size,entry.hash))
            return QString("native-direct-code-mismatch");
        // CUT/DIS/SMTH CUT deliberately retain their complete LIVE/Replay branch.
        if(!matches(0x1046aff4cULL,420,"b0414fbfb41145446ccc478b533996879574498613bf6bf4aff55660e0f73465"))
            return QString("native-direct-alternate-code-mismatch");
        return QString();
    }();
    return status;
#else
    return "unsupported-native-direct-architecture";
#endif
}
inline SpeedEditorOriginalCommands::Outcome resolve(const QString &key,const QString &gesture,
        const std::function<QString()> &available=capability,
        const std::function<bool(const QString &)> &sourcePolicy=[](const QString &){return false;},
        const SpeedEditorNativeSource *source=nullptr) {
    const auto entry=body(key);
    if(!entry || !available || !available().isEmpty() || !sourcePolicy || !sourcePolicy(key))return {};
    using Originals=SpeedEditorOriginalCommands;
    Originals::Outcome outcome;outcome.policy=SpeedEditorGesturePolicy{false,1,false};
    if(source) {
        if(!source->valid)return {};
        if(!source->entered) {outcome.kind=Originals::Kind::NoAction;return outcome;}
        // The physical key remains the assignment destination. A native remap
        // to another logical family requires that family's real implementation.
        if(source->logicalKey!=entry->rawKey)return {};
    }
    if(gesture=="double_press") {
        outcome.kind=Originals::Kind::NoAction;return outcome;
    }
    // A deferred long press must still perform the original rawdown action;
    // these families have no independent native Hold or Double detector.
    if(gesture=="press" || gesture=="hold") {
        const auto id=commandId(*entry);
        outcome.kind=Originals::Kind::Command;outcome.command={id,id,{}};return outcome;
    }
    // Native held wheel needs physical suppression of ordinary jog while
    // retaining native Shuttle processing. A GUI action cannot implement it.
    return {};
}
struct Result {bool ok=false;QString reason;};
struct Api {
    std::function<QString()> admission;
    std::function<QPointer<QObject>()> owner;
    std::function<void(const Body &,QObject *)> invoke;
};
inline Api nativeApi() {
    return {capability,[] {
        const auto &image=MacNativeImageVerification::supportedImage();
        if(!image.valid || !MacSpeedEditorOperationReader::guiThread())return QPointer<QObject>{};
        const auto address=MacSpeedEditorOperationReader::initializedOwner(image.slide);
        if(!address)return QPointer<QObject>{};
        auto *owner=reinterpret_cast<QObject *>(address);
        return owner->thread()==QThread::currentThread()?QPointer<QObject>(owner):QPointer<QObject>{};
    },[](const Body &entry,QObject *owner) {
        const auto address=MacNativeImageVerification::supportedImage().slide+entry.address;
        if(QLatin1String(entry.key)=="sync_bin")
            reinterpret_cast<void (*)(QObject *,bool)>(address)(owner,true);
        else if(QLatin1String(entry.key)=="stop_play")
            reinterpret_cast<void (*)()>(address)();
        else reinterpret_cast<void (*)(QObject *)>(address)(owner);
    }};
}
class Command {
public:
    explicit Command(Api api=nativeApi()):api(std::move(api)) {}
    Result execute(const NativeCommandIdentity::Command &command) const {
        const auto entry=bodyForCommand(command);
        if(!entry)return {false,"native-direct-command-unavailable"};
        if(!MacSpeedEditorOperationReader::guiThread())return {false,"native-direct-requires-gui-thread"};
        const auto port=api;const auto retained=busy;
        if(*retained)return {false,"native-direct-reentrant"};
        *retained=true;Guard guard{retained};
        if(!port.admission || !port.owner || !port.invoke)return {false,"native-direct-adapter-unavailable"};
        const auto reason=port.admission();if(!reason.isEmpty())return {false,reason};
        const auto owner=port.owner();
        if(!owner)return {false,"native-direct-owner-unavailable"};
        if(owner->thread()!=QThread::currentThread())return {false,"native-direct-owner-thread-mismatch"};
        try {port.invoke(*entry,owner.data());}
        catch(...) {return {false,"native-direct-invocation-failed"};}
        // Native bodies may reenter the UI. Do not dereference a retired owner
        // or retry an action which may already have changed the application.
        return {true,{}};
    }
private:
    Api api;
    std::shared_ptr<bool> busy=std::make_shared<bool>(false);
    struct Guard {std::shared_ptr<bool> busy;~Guard(){*busy=false;}};
};
}
