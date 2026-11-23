// SPDX-License-Identifier: MIT
#pragma once
#include "speededitoroperationreader.h"
#include "speededitorcloseupobservation.h"
#include "../../core/speededitorcaptureepoch.h"
#include "../../core/speededitoroperationwindows.h"
#include <QJsonObject>
#include <QList>
#include <array>
#include <atomic>
#include <mach/mach_time.h>
#include <pthread.h>

namespace Unbound::MacSpeedEditorOperationObservation {
// Observes native detector calls and command-consumer windows, forwarding every
// native call once. Owns bounded capture accounting, not lease installation.
using Snapshot=MacSpeedEditorOperationReader::Snapshot;
using Windows=SpeedEditorOperationWindows<Snapshot>;
using Completion=Windows::Completion;
using Activate=void (*)(QObject *,const QMetaObject *,int,void **);
using Reader=int (*)(void *);
using Unlock=int (*)(void *);
using Pop=int (*)(void *,int *,int *);
using CloseUpSnapshot=MacSpeedEditorCloseUpObservation::Snapshot;
using CloseUpReader=CloseUpSnapshot (*)(const Snapshot &,std::uintptr_t);
inline CloseUpSnapshot closeUpSnapshot(const Snapshot &owner,std::uintptr_t slide) {
    return owner.valid?MacSpeedEditorCloseUpObservation::snapshot(owner.owner,slide):CloseUpSnapshot{};
}
struct ReaderScope {
    std::uintptr_t event=0;
    bool popped=false;
    int selector=0,value=0;
};
inline ReaderScope *&readerScope() {static thread_local ReaderScope *value=nullptr;return value;}
struct Event {
    Windows::Window window;
    CloseUpSnapshot closeUpBefore,closeUpAfter;
    std::uint64_t ticks=0,ownerEpisode=0;
    bool signal=false;
    int signalIndex=-1,detectorResult=-1,detectorState=-1,familyKind=-1;
};
struct Slot {Event event;std::atomic<bool> ready{false};};
struct State {
    SpeedEditorCaptureEpoch capture;
    std::atomic<std::uintptr_t> slide{0},originalActivate{0},originalReader{0},originalUnlock{0},originalPop{0};
    std::atomic<unsigned> next{0},drops{0},errors{0};
    std::array<Slot,32768> records;
    // Native observation is restricted to the application's GUI thread.
    Windows windows;
    MacSpeedEditorOperationReader::Lifetime lifetime;
    CloseUpSnapshot pendingCloseUp;
    unsigned consumed=0;
    unsigned readerDepth=0;
    std::uintptr_t episodeOwner=0;
    std::uint64_t episode=0;
};
inline State &state() {static auto *value=new State;return *value;}
inline void record(Event event,SpeedEditorCaptureEpoch::Token token) {
    auto &s=state();SpeedEditorCaptureEpoch::Writer writer(s.capture,token);if(!writer)return;
    if(event.window.before.valid) {
        if(s.episodeOwner!=event.window.before.owner) {s.episodeOwner=event.window.before.owner;++s.episode;}
        event.ownerEpisode=s.episode;
    }
    if(!event.window.after.valid || (event.window.before.valid && event.window.after.owner!=event.window.before.owner))s.episodeOwner=0;
    const auto index=s.next.fetch_add(1,std::memory_order_relaxed);
    if(index>=s.records.size()) {s.drops.fetch_add(1,std::memory_order_relaxed);return;}
    event.ticks=mach_absolute_time();s.records[index].event=event;s.records[index].ready.store(true,std::memory_order_release);
}
inline void finish(Completion why) {
    auto &s=state();if(!s.windows.pending())return;
    const auto token=s.windows.epoch();
    Event event;
    const auto ticks=mach_absolute_time();const auto after=s.lifetime.after(s.slide.load(std::memory_order_relaxed));
    if(s.windows.finish(after,why,event.window,ticks)) {
        event.closeUpBefore=s.pendingCloseUp;event.closeUpAfter=closeUpSnapshot(after,s.slide.load(std::memory_order_relaxed));
        record(event,token);
    }
    s.pendingCloseUp={};
    s.lifetime.clear();
}
inline bool prepareCapture() {
    auto &s=state();if(!s.capture.idle() || !MacSpeedEditorOperationReader::guiThread())return false;
    s.windows.reset();s.lifetime.clear();s.pendingCloseUp={};s.readerDepth=0;s.consumed=0;s.episode=0;s.episodeOwner=0;
    for(auto &entry:s.records)entry.ready.store(false,std::memory_order_relaxed);
    s.next.store(0);s.drops.store(0);s.errors.store(0);return true;
}
inline bool arm() {return state().capture.arm();}
inline void disarm() {
    if(MacSpeedEditorOperationReader::guiThread())finish(Completion::Disarmed);
    state().capture.disarm();
}
inline unsigned inFlight() {return state().capture.inFlight();}
inline QJsonObject snapshotJson(const Snapshot &value) {
    QJsonObject json{{"available",value.valid}};if(!value.valid)return json;
    json.insert("page",value.page);json.insert("uiOperationKind",value.kind);json.insert("alternateKind",value.alternate);
    json.insert("activeValue",value.activeValue);
    json.insert("transactionPresent",value.transaction!=0);json.insert("nativeTargetsNonempty",value.targetNonempty);
    json.insert("nativeUpdateInteger",value.deltaInteger);json.insert("nativeUpdateFraction",value.deltaFraction);return json;
}
inline const char *completionName(Completion value) {
    switch(value) {
    case Completion::NextRead:return "next-native-command-read";
    case Completion::ConsumerUnlock:return "native-consumer-unlock";
    case Completion::SignalReturn:return "native-signal-return";
    case Completion::NativeException:return "native-exception";
    case Completion::UnprovenUnlock:return "unproven-consumer-unlock";
    case Completion::Superseded:return "reader-reentrancy-or-replacement";
    case Completion::Disarmed:return "capture-disarmed";
    }
    return "unknown";
}
inline QList<QJsonObject> drain() {
    QList<QJsonObject> result;auto &s=state();if(!MacSpeedEditorOperationReader::guiThread())return result;
    constexpr unsigned batch=256;
    while(result.size()<int(batch) && s.consumed<s.records.size() && s.records[s.consumed].ready.load(std::memory_order_acquire)) {
        const auto &event=s.records[s.consumed++].event;const auto &w=event.window;
        result.push_back({{"source","native-operation-observation"},{"stage",event.signal?"detector-signal-window":"consumer-selector-window"},
            {"recordIndex",int(s.consumed-1)},
            {"ticks",QString::number(event.ticks)},{"sequence",QString::number(w.sequence)},
            {"beginTicks",QString::number(w.beginTicks)},{"endTicks",QString::number(w.endTicks)},
            {"ownerEpisode",QString::number(event.ownerEpisode)},{"selector",w.selector},{"value",w.value},
            {"signalIndex",event.signalIndex},{"detectorResult",event.detectorResult},{"detectorState",event.detectorState},
            {"familyKind",event.familyKind},{"windowComplete",w.complete},{"completion",completionName(w.completion)},
            {"sameOwner",w.before.valid && w.after.valid && w.before.owner==w.after.owner},
            {"transactionChanged",w.before.valid && w.after.valid && w.before.transaction!=w.after.transaction},
            {"before",snapshotJson(w.before)},{"after",snapshotJson(w.after)},
            {"closeUpBefore",MacSpeedEditorCloseUpObservation::json(event.closeUpBefore,s.slide.load(std::memory_order_relaxed))},
            {"closeUpAfter",MacSpeedEditorCloseUpObservation::json(event.closeUpAfter,s.slide.load(std::memory_order_relaxed))}});
    }
    return result;
}
inline QJsonObject stats() {
    const auto &s=state();return {{"records",int(s.next.load())},{"drained",int(s.consumed)},
        {"drops",int(s.drops.load())},{"errors",int(s.errors.load())},{"pendingWindow",s.windows.pending()}};
}
inline bool unread() {
    const auto &s=state();return s.consumed<qMin<unsigned>(s.next.load(),unsigned(s.records.size()));
}
}

// These ordinary C++ wrappers retain native exception unwinding. Observation
// failures never swallow a native exception or synthesize native success.
inline int OpenGateSpeedEditorOperationReadAt(void *event,std::uintptr_t link) {
    using namespace Unbound::MacSpeedEditorOperationObservation;
    auto &s=state();const auto original=reinterpret_cast<Reader>(s.originalReader.load(std::memory_order_acquire));
    const auto token=s.capture.token();
    const auto slide=s.slide.load(std::memory_order_relaxed);
    if(!token || link-slide!=0x102d061b4ULL || !Unbound::MacSpeedEditorOperationReader::guiThread())return original(event);
    Unbound::SpeedEditorCaptureEpoch::Writer scope(s.capture,token);if(!scope)return original(event);
    const auto address=reinterpret_cast<std::uintptr_t>(event);
    const auto stackTop=reinterpret_cast<std::uintptr_t>(pthread_get_stackaddr_np(pthread_self()));
    const auto stackSize=pthread_get_stacksize_np(pthread_self());
    std::uintptr_t vptr=0;
    if(address<stackTop-stackSize || address>stackTop-0x5c ||
       !Unbound::MacSpeedEditorOperationReader::read(address,vptr) || vptr!=slide+0x11d305ae0ULL) {
        s.errors.fetch_add(1);finish(Completion::Superseded);return original(event);
    }
    const bool nested=s.readerDepth++!=0;
    if(nested)s.errors.fetch_add(1);
    finish(nested || (s.windows.pending() && s.windows.event()!=address)?Completion::Superseded:Completion::NextRead);
    ReaderScope local{address};auto *previous=readerScope();readerScope()=&local;
    struct Exit {State &s;ReaderScope *previous;bool returned=false;~Exit() {readerScope()=previous;--s.readerDepth;if(!returned) {s.errors.fetch_add(1);finish(Completion::NativeException);}}} exit{s,previous};
    const auto result=original(event);exit.returned=true;
    if(!local.popped)s.errors.fetch_add(1); // No current native receiver: event bytes may be stale.
    if(!nested && local.popped && s.capture.token()==token && Windows::relevant(local.selector)) {
        const auto before=Unbound::MacSpeedEditorOperationReader::snapshot(slide);
        if(s.windows.begin(token,address,local.selector,local.value,before,mach_absolute_time())) {
            s.lifetime.capture(before);s.pendingCloseUp=closeUpSnapshot(before,slide);
        }
        else s.errors.fetch_add(1);
    }
    return result;
}
extern "C" __attribute__((noinline)) inline int OpenGateSpeedEditorOperationRead(void *event) {
    return OpenGateSpeedEditorOperationReadAt(event,reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
inline int OpenGateSpeedEditorOperationPopAt(void *receiver,int *selector,int *value,std::uintptr_t link) {
    using namespace Unbound::MacSpeedEditorOperationObservation;
    auto &s=state();const auto original=reinterpret_cast<Pop>(s.originalPop.load(std::memory_order_acquire));
    auto *scope=readerScope();const auto slide=s.slide.load(std::memory_order_relaxed);
    const bool observed=s.capture.token() && scope && link-slide==0x1010cbfbcULL &&
        reinterpret_cast<std::uintptr_t>(selector)==scope->event+0x54 && reinterpret_cast<std::uintptr_t>(value)==scope->event+0x58;
    const auto result=original(receiver,selector,value);
    if(observed) {
        scope->popped=Unbound::MacSpeedEditorOperationReader::read(reinterpret_cast<std::uintptr_t>(selector),scope->selector) &&
            Unbound::MacSpeedEditorOperationReader::read(reinterpret_cast<std::uintptr_t>(value),scope->value);
    }
    return result;
}
extern "C" __attribute__((noinline)) inline int OpenGateSpeedEditorOperationPop(void *receiver,int *selector,int *value) {
    return OpenGateSpeedEditorOperationPopAt(receiver,selector,value,reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
inline int OpenGateSpeedEditorOperationUnlockAt(void *lock,std::uintptr_t link) {
    using namespace Unbound::MacSpeedEditorOperationObservation;
    auto &s=state();const auto original=reinterpret_cast<Unlock>(s.originalUnlock.load(std::memory_order_acquire));
    const auto slide=s.slide.load(std::memory_order_relaxed);
    if(s.capture.token() && reinterpret_cast<std::uintptr_t>(lock)==slide+0x11dd35660ULL && Unbound::MacSpeedEditorOperationReader::guiThread()) {
        finish(link-slide==0x102d12470ULL?Completion::ConsumerUnlock:Completion::UnprovenUnlock);
    }
    return original(lock);
}
extern "C" __attribute__((noinline)) inline int OpenGateSpeedEditorOperationUnlock(void *lock) {
    return OpenGateSpeedEditorOperationUnlockAt(lock,reinterpret_cast<std::uintptr_t>(__builtin_return_address(0)));
}
// The guarded native entry supplies the already validated owner/family/detector
// snapshot. This single body owns signal lifetime and exception accounting.
inline void OpenGateSpeedEditorOperationSignalWindow(QObject *sender,const QMetaObject *meta,int index,void **arguments,
    const Unbound::MacSpeedEditorOperationObservation::Snapshot &before,int family,int detectorResult,int detectorState,
    Unbound::SpeedEditorCaptureEpoch::Token token,std::uintptr_t slide,
    Unbound::MacSpeedEditorOperationReader::SnapshotReader readSnapshot=&Unbound::MacSpeedEditorOperationReader::snapshot,
    Unbound::MacSpeedEditorOperationObservation::CloseUpReader readCloseUp=&Unbound::MacSpeedEditorOperationObservation::closeUpSnapshot) {
    using namespace Unbound::MacSpeedEditorOperationObservation;
    auto &s=state();const auto original=reinterpret_cast<Activate>(s.originalActivate.load(std::memory_order_acquire));
    Unbound::SpeedEditorCaptureEpoch::Writer scope(s.capture,token);if(!scope) {original(sender,meta,index,arguments);return;}
    Event event;event.window.before=before;
    event.closeUpBefore=readCloseUp(before,slide);
    Unbound::MacSpeedEditorOperationReader::Lifetime lifetime;lifetime.capture(event.window.before);
    event.signal=true;event.familyKind=family;event.signalIndex=index;event.window.epoch=token;
    event.window.beginTicks=mach_absolute_time();
    event.detectorResult=detectorResult;event.detectorState=detectorState;
    struct SignalExit {
        Event &event;Unbound::MacSpeedEditorOperationReader::Lifetime &lifetime;std::uintptr_t slide;
        Unbound::MacSpeedEditorOperationReader::SnapshotReader readSnapshot;CloseUpReader readCloseUp;bool returned=false;
        ~SignalExit() {
            if(!returned) {event.window.endTicks=mach_absolute_time();event.window.after=lifetime.after(slide,readSnapshot);
                if(state().capture.token()==event.window.epoch && event.window.after.valid)
                    event.closeUpAfter=readCloseUp(event.window.after,slide);
                event.window.completion=Completion::NativeException;
                event.window.complete=false;state().errors.fetch_add(1);record(event,event.window.epoch);}
        }
    } exit{event,lifetime,slide,readSnapshot,readCloseUp};
    original(sender,meta,index,arguments);
    exit.returned=true;event.window.endTicks=mach_absolute_time();event.window.after=lifetime.after(slide,readSnapshot);event.window.complete=true;event.window.completion=Completion::SignalReturn;
    if(s.capture.token()==token && event.window.after.valid)event.closeUpAfter=readCloseUp(event.window.after,slide);
    record(event,token);
}
extern "C" __attribute__((noinline)) inline void OpenGateSpeedEditorOperationActivate(QObject *sender,const QMetaObject *meta,int index,void **arguments) {
    using namespace Unbound::MacSpeedEditorOperationObservation;
    auto &s=state();const auto original=reinterpret_cast<Activate>(s.originalActivate.load(std::memory_order_acquire));
    const auto token=s.capture.token();const auto slide=s.slide.load(std::memory_order_relaxed);
    if(!token || reinterpret_cast<std::uintptr_t>(meta)!=slide+0x11d4deec0ULL || arguments || (index!=0 && index!=1) ||
       !Unbound::MacSpeedEditorOperationReader::guiThread()) {original(sender,meta,index,arguments);return;}
    const auto before=Unbound::MacSpeedEditorOperationReader::snapshot(slide);
    const auto family=Unbound::MacSpeedEditorOperationReader::family(slide,before,sender);
    if(!family || sender->thread()!=QThread::currentThread()) {original(sender,meta,index,arguments);return;}
    int result=-1,detectorState=-1;
    Unbound::MacSpeedEditorOperationReader::read(reinterpret_cast<std::uintptr_t>(sender)+0x20,result);
    Unbound::MacSpeedEditorOperationReader::read(reinterpret_cast<std::uintptr_t>(sender)+0x14,detectorState);
    OpenGateSpeedEditorOperationSignalWindow(sender,meta,index,arguments,before,family,result,detectorState,token,slide);
}
